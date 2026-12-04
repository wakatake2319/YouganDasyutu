#pragma once
#include <string>

// ステージデータ構造体
struct MapData {
	std::string mapCsv;
	int coinNumber;	
	std::string enemyPopCsv;
};
extern const MapData kStageData[];

// ゴールを表示させるために必要なコイン数のデータ構造体
struct GoalCoinData {
	int requiredCoinCount;
};
extern const GoalCoinData kGoalCoinData[];

// 溶岩停止データ構造体
struct LavaStopData {
	float stopTime;
};
extern const LavaStopData kLavaStopData[];

// マップCSV保存データ構造体
struct MapCSVSaveData {
	std::string saveMapCsv;
};
extern const MapCSVSaveData kMapCSVSaveData[];

// マップCSV読み込みデータ構造体
struct MapCSVLoadData {
	std::string loadMapCsv;
};
extern const MapCSVLoadData kMapCSVLoadData[];



