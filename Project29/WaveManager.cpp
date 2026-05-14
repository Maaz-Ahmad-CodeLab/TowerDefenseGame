#include "WaveManager.h"
using namespace std;

WaveManager::WaveManager() :currentWave(0), waveActive(false), spawnIndex(0), timer(0.f) {
	buildWaves();
}

//Helper macros to make wave building readable
#define B(d) {SpawnInfo::BASIC, d}
#define F(d) {SpawnInfo::FAST, d}
#define T(d) {SpawnInfo::TANK, d}
#define V(d) {SpawnInfo::FLYING, d}
#define S(d) {SpawnInfo::SPLITTER, d}

//Wave 1 : 8 basic enemies
void WaveManager::buildWaves() {
	//Wave 1 : 8 basic enemies
	waves.push_back({ {B(0), B(1.5), B(3), B(4.5), B(6), B(7.5), B(9),  B(10.5)} });

	//Wave 2 : basics + fast enemies
	waves.push_back({ {B(0), B(1.5), F(2), B(3.5), F(4), B(5.5), F(6), F(7), B(8), B(9.5)} });

	//Wave 3 : basic + tanks + flyers
	waves.push_back({ {T(0), B(1), B(2), V(2.5), T(4), B(5), V(6), B(7), T(9), V(10), B(11)} });

	//Wave 4 : mixed everything
	waves.push_back({ {B(0), F(0.5), S(1), B(2), T(3), V(3.5), F(4), S(5), B(6), T(7), V(7.5), B(8),
		F(9), S(10), T(11)} });

	//Wave 5 : boss wave - multiple
	waves.push_back({ {T(0), T(1), S(2), S(3), F(3.5), F(4), F(4.5), V(5), B(5.5), B(6), B(6.5),
		T(8), S(9), V(9.5), T(11), S(12), F(13), F(13.5), T(15), V(15.5)}});
}

#undef B
#undef F
#undef T
#undef V
#undef S

void WaveManager::startNextWave() {
	if (currentWave >= (int)waves.size()) return;
	waveActive = true;
	spawnIndex = 0;
	timer = 0.f;
}

void WaveManager::update(float dt, SpawnCallback cb, float spawnX, float spawnY) {
	if (!waveActive) return;

	const WaveDef& wave = waves[currentWave];
	if (spawnIndex >= (int)wave.spawns.size()) {
		//All enemies for this wave have been queued
		waveActive = false;
		currentWave++;
		return;
	}

	timer -= dt;
	if (timer > 0.f) return;

	//Spawn the next enemy
	const SpawnInfo& info = wave.spawns[spawnIndex];
	cb(info.type, spawnX, spawnY);
	spawnIndex++;

	//Set timer for next spawn and Use delay of the next entry if exists
	if (spawnIndex < (int)wave.spawns.size()) {
		timer = wave.spawns[spawnIndex].delay;
	}
	else {
		timer = 9999.f; // will be reset when the wave ends
	}
}