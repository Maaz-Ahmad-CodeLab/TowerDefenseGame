#pragma once
#include "Enemy.h"
#include <vector>
#include <queue>
#include <functional>
#include <SFML/Graphics.hpp>
using namespace std;

//=======EnemySpawnInfo=======
struct SpawnInfo {
	enum Type{BASIC, FAST, TANK, FLYING, SPLITTER};
	Type type;
	float delay; //seconds after wave start
};

//=======WaveManager=======
class WaveManager {
private:
	struct WaveDef {
		vector<SpawnInfo>spawns;
	};
	vector<WaveDef> waves;
	int currentWave;
	bool waveActive;
	int spawnIndex;
	float timer;

	void buildWaves();

public:
	using SpawnCallback = function<void(SpawnInfo::Type, float x, float y)>;

	WaveManager();

	void startNextWave();
	void update(float dt, SpawnCallback cb, float spawnX, float spawnY);

	bool isWaveActive() const { return waveActive; }
	bool allWavesDone() const { return currentWave >= (int)waves.size(); }
	int getCurrentWave() const { return currentWave; }
	int getTotalWaves() const { return (int)waves.size(); }
};