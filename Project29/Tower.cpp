#include "Tower.h"
#include <cmath>
#include <algorithm>

// ─────────────────────────────────────────────────────────────
//  Projectile
// ─────────────────────────────────────────────────────────────
Projectile::Projectile(float sx, float sy, Enemy* t, int dmg,
    float spd, const std::string& sprKey)
    : x(sx), y(sy), vx(0), vy(0),
    damage(dmg), speed(spd), active(true), target(t),
    spriteKey(sprKey)
{
    float dx = t->getX() - sx, dy = t->getY() - sy;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len > 0.f) { vx = (dx / len) * spd; vy = (dy / len) * spd; }
}

void Projectile::update(float dt) {
    if (!active) return;
    if (!target || !target->isAlive()) { active = false; return; }
    float dx = target->getX() - x, dy = target->getY() - y;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (dist < 6.f) { target->takeDamage(damage); active = false; return; }
    vx = (dx / dist) * speed; vy = (dy / dist) * speed;
    x += vx * dt; y += vy * dt;
}

void Projectile::render(sf::RenderWindow& window) const {
    if (!active) return;
    sf::Sprite spr = makeSprite(spriteKey, x, y, 10.f);
    window.draw(spr);
}

// ─────────────────────────────────────────────────────────────
//  Tower (abstract base)
// ─────────────────────────────────────────────────────────────
Tower::Tower(float x, float y, float range, int damage,
    float fireRate, int cost,
    const std::string& name,
    const std::string& spriteKey,
    const std::string& projKey)
    : Entity(x, y, 999, name),
    range(range), fireRate(fireRate), fireCooldown(0.f),
    damage(damage), cost(cost), level(1),
    spriteKey(spriteKey), projKey(projKey)
{
}

bool Tower::inRange(Enemy* e) const {
    float dx = e->getX() - x, dy = e->getY() - y;
    return std::sqrt(dx * dx + dy * dy) <= range;
}

Enemy* Tower::findTarget(std::vector<Enemy*>& enemies) const {
    Enemy* best = nullptr; float bestP = -1.f;
    for (Enemy* e : enemies) {
        if (!e || !e->isAlive() || !inRange(e)) continue;
        if (e->getProgress() > bestP) { bestP = e->getProgress(); best = e; }
    }
    return best;
}

void Tower::updateProjectiles(float dt, std::vector<Enemy*>&) {
    for (auto& p : projectiles) p.update(dt);
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(),
            [](const Projectile& p) { return !p.active; }),
        projectiles.end());
}

void Tower::renderProjectiles(sf::RenderWindow& window) {
    for (const auto& p : projectiles) p.render(window);
}

void Tower::drawRangeCircle(sf::RenderWindow& window) const {
    sf::CircleShape ring(range);
    ring.setOrigin(range, range);
    ring.setPosition(x, y);
    ring.setFillColor(sf::Color(255, 255, 255, 12));
    ring.setOutlineColor(sf::Color(255, 255, 255, 50));
    ring.setOutlineThickness(1.f);
    window.draw(ring);
}

void Tower::render(sf::RenderWindow& window) {
    drawRangeCircle(window);
    // Draw the tower sprite centred on the tile
    sf::Sprite spr = makeSprite(spriteKey, x, y, 36.f);
    window.draw(spr);

    // Level-2 gold dot
    if (level == 2) {
        sf::CircleShape dot(5.f); dot.setOrigin(5, 5); dot.setPosition(x, y);
        dot.setFillColor(sf::Color(255, 220, 0));
        window.draw(dot);
    }
}

void Tower::upgrade() {
    level = 2; damage = (int)(damage * 1.5f);
    range *= 1.2f; fireRate *= 1.3f;
}

// ─────────────────────────────────────────────────────────────
//  CannonTower
// ─────────────────────────────────────────────────────────────
CannonTower::CannonTower(float x, float y)
    : Tower(x, y, 120.f, 60, 0.8f, 100, "CannonTower", "tower_cannon", "proj_cannon") {
}

void CannonTower::attack(std::vector<Enemy*>& enemies, float dt) {
    fireCooldown -= dt;
    if (fireCooldown > 0.f) return;
    Enemy* t = findTarget(enemies); if (!t) return;
    projectiles.emplace_back(x, y, t, damage, 300.f, projKey);
    fireCooldown = 1.f / fireRate;
}

// ─────────────────────────────────────────────────────────────
//  SniperTower
// ─────────────────────────────────────────────────────────────
SniperTower::SniperTower(float x, float y)
    : Tower(x, y, 250.f, 45, 0.5f, 125, "SniperTower", "tower_sniper", "proj_sniper") {
}

void SniperTower::attack(std::vector<Enemy*>& enemies, float dt) {
    fireCooldown -= dt;
    if (fireCooldown > 0.f) return;
    Enemy* t = findTarget(enemies); if (!t) return;
    projectiles.emplace_back(x, y, t, damage, 500.f, projKey);
    fireCooldown = 1.f / fireRate;
}

// ─────────────────────────────────────────────────────────────
//  MachineGunTower
// ─────────────────────────────────────────────────────────────
MachineGunTower::MachineGunTower(float x, float y)
    : Tower(x, y, 100.f, 12, 5.f, 80, "MachineGunTower", "tower_machinegun", "proj_mg") {
}

void MachineGunTower::attack(std::vector<Enemy*>& enemies, float dt) {
    fireCooldown -= dt;
    if (fireCooldown > 0.f) return;
    Enemy* t = findTarget(enemies); if (!t) return;
    projectiles.emplace_back(x, y, t, damage, 400.f, projKey);
    fireCooldown = 1.f / fireRate;
}

// ─────────────────────────────────────────────────────────────
//  SlowTower
// ─────────────────────────────────────────────────────────────
SlowTower::SlowTower(float x, float y)
    : Tower(x, y, 110.f, 0, 0.f, 90, "SlowTower", "tower_slow", "proj_mg"),
    slowFactor(0.4f), pulseTimer(0.f) {
}

void SlowTower::attack(std::vector<Enemy*>& enemies, float dt) {
    pulseTimer += dt;
    for (Enemy* e : enemies) {
        if (!e || !e->isAlive()) continue;
        if (inRange(e)) {
            float slowed = e->getSpeed() * slowFactor;
            if (e->getCurrentSpeed() > slowed) e->setCurrentSpeed(slowed);
        }
        else {
            e->resetSpeed();
        }
    }
}

void SlowTower::render(sf::RenderWindow& window) {
    // Pulsing icy aura
    float pulse = std::sin(pulseTimer * 3.f) * 0.5f + 0.5f;
    sf::CircleShape aura(range);
    aura.setOrigin(range, range); aura.setPosition(x, y);
    aura.setFillColor(sf::Color(0, 200, 230, (sf::Uint8)(20 + pulse * 25)));
    aura.setOutlineColor(sf::Color(0, 220, 255, (sf::Uint8)(60 + pulse * 80)));
    aura.setOutlineThickness(2.f);
    window.draw(aura);

    // Sprite on top
    sf::Sprite spr = makeSprite(spriteKey, x, y, 36.f);
    window.draw(spr);
}

// ─────────────────────────────────────────────────────────────
//  LightningTower
// ─────────────────────────────────────────────────────────────
LightningTower::LightningTower(float x, float y)
    : Tower(x, y, 130.f, 30, 1.2f, 150, "LightningTower", "tower_lightning", "proj_lightning"),
    chainCount(3) {
}

void LightningTower::attack(std::vector<Enemy*>& enemies, float dt) {
    fireCooldown -= dt;
    for (auto& b : bolts) b.life -= dt;
    bolts.erase(std::remove_if(bolts.begin(), bolts.end(),
        [](const LightningBolt& b) { return b.life <= 0.f; }), bolts.end());

    if (fireCooldown > 0.f) return;

    std::vector<Enemy*> inRng;
    for (Enemy* e : enemies)
        if (e && e->isAlive() && inRange(e)) inRng.push_back(e);
    if (inRng.empty()) return;

    std::sort(inRng.begin(), inRng.end(), [](Enemy* a, Enemy* b) {
        return a->getProgress() > b->getProgress(); });

    int hits = std::min(chainCount, (int)inRng.size());
    sf::Vector2f prev(x, y);
    for (int i = 0; i < hits; ++i) {
        inRng[i]->takeDamage(damage);
        sf::Vector2f cur(inRng[i]->getX(), inRng[i]->getY());
        bolts.push_back({ prev,cur,0.15f });
        prev = cur;
    }
    fireCooldown = 1.f / fireRate;
}

void LightningTower::render(sf::RenderWindow& window) {
    drawRangeCircle(window);

    // Sprite
    sf::Sprite spr = makeSprite(spriteKey, x, y, 36.f);
    window.draw(spr);

    // Draw active lightning bolt lines over the sprite
    for (const auto& b : bolts) {
        sf::Uint8 alpha = (sf::Uint8)(b.life / 0.15f * 255);
        sf::Vertex line[2];
        line[0].position = b.a; line[0].color = sf::Color(255, 255, 120, alpha);
        line[1].position = b.b; line[1].color = sf::Color(180, 180, 255, alpha);
        window.draw(line, 2, sf::Lines);
    }
    renderProjectiles(window);
}