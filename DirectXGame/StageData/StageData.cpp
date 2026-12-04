#include "StageData.h"

const MapData kStageData[] = {
    {"Resources/map/map1.csv", 2, "Resources/PopEnemy_csv/PopEnemyMap1.csv"},
    {"Resources/map/map2.csv", 3, "Resources/PopEnemy_csv/PopEnemyMap2.csv"},
    {"Resources/map/map3.csv", 4, "Resources/PopEnemy_csv/PopEnemyMap3.csv"},
    {"Resources/map/map4.csv", 6, "Resources/PopEnemy_csv/PopEnemyMap4.csv"},
    {"Resources/map/map5.csv", 7, "Resources/PopEnemy_csv/PopEnemyMap5.csv"},
};

const GoalCoinData kGoalCoinData[] = {
    {2}, // ステージ1のゴールに必要なコイン数
    {3}, // ステージ2のゴールに必要なコイン数
    {4}, // ステージ3のゴールに必要なコイン数
    {6}, // ステージ4のゴールに必要なコイン数
    {7}  // ステージ5のゴールに必要なコイン数
};

const LavaStopData kLavaStopData[] = {
    {0.5f},  // ステージ1の溶岩停止時間
    {1.0f}, // ステージ2の溶岩停止時間
    {2.0f}, // ステージ3の溶岩停止時間
    {0.5f}, // ステージ4の溶岩停止時間
    {0.075f}  // ステージ5の溶岩停止時間
};

const MapCSVSaveData kMapCSVSaveData[] = {
    {"Resources/map/map1.csv"}, 
    {"Resources/map/map2.csv"}, 
    {"Resources/map/map3.csv"}, 
    {"Resources/map/map4.csv"}, 
    {"Resources/map/map5.csv"}
};
const MapCSVLoadData kMapCSVLoadData[] = {
    {"Resources/map/map1.csv"}, 
    {"Resources/map/map2.csv"}, 
    {"Resources/map/map3.csv"}, 
    {"Resources/map/map4.csv"}, 
    {"Resources/map/map5.csv"}
};