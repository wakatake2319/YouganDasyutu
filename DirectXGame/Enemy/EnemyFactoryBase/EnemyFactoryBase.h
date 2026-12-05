#pragma once
#include "Enemy.h"
#include "KamataEngine.h"
#include <memory>

class MapChipField;

class EnemyFactoryBase {
public:
	virtual ~EnemyFactoryBase() = default;

	virtual std::unique_ptr<Enemy> CreateEnemy(KamataEngine::Model* model, KamataEngine::Camera* camera, MapChipField* mapChipField, const KamataEngine::Vector3& position) = 0;
};