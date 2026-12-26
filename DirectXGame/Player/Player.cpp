#define NOMINMAX

#include "Player.h"
#include "MapChipField.h"
#include <algorithm>
#include <cassert>
#include <numbers>
void Player::Update() {


	// =========================
	// Behavior遷移の実装
	// =========================
	if (behaviorRequest_ != Behavior::kUnknown) {
		// 振る舞いを変更する
		behavior_ = behaviorRequest_;
		// 各振る舞いごとの初期化を実行
		switch (behavior_) {

		// 通常行動
		case Behavior::kRoot:
		default:
			BehaviorRootInitialize();
			break;

		// 攻撃行動
		case Behavior::kAttack:
			BehaviorAttackInitialize();
			break;
		}
		// 振る舞いリクエストを初期化
		behaviorRequest_ = Behavior::kUnknown;
	}

	// =====================================
	// 現在のビヘイビアに応じた毎フレームの処理
	// =====================================
	switch (behavior_) {
	// 通常行動
	case Behavior::kRoot:
	default:
		BehaviorRootUpdate();
		break;

	// 攻撃行動
	case Behavior::kAttack:
		BehaviorAttackUpdate();
		break;
	}

	// BehaviorAttackUpdate();

	// BehaviorRootUpdate();

	worldTransform_.rotation_.x = baseRotationX_ + attackRecoilX_;

	WorldTransformUpdate(worldTransform_);
	WorldTransformUpdate(worldTransformAttack_);

	UpdateAttackHitBox();
}

// ================================
// 通常行動更新
// ================================
void Player::BehaviorRootInitialize() {}

void Player::BehaviorRootUpdate() {

	if (!isDeath_) {

		// 移動入力
		InputMove();

		// 衝突情報を初期化
		CollisionMapInfo collisionMapInfo = {};
		collisionMapInfo.move = velocity_;
		collisionMapInfo.landing = false;
		collisionMapInfo.wallContact = false;

		// マップ衝突チェック
		MapCollision(collisionMapInfo);

		// 移動
		worldTransform_.translation_ += collisionMapInfo.move;

		// 天井接触による落下開始
		if (collisionMapInfo.ceilingCollisionFlag) {
			velocity_.y = kCeilingCollisionFallStart;
		}

		// 接地判定
		isGround(collisionMapInfo);

		// =========================
		// 旋回制御
		// =========================
		if (turnTimer_ > 0.0f) {

			// タイマーを進める
			turnTimer_ = std::max(turnTimer_ - kTimeScale, 0.0f);

			// 左右の自キャラ角度テーブル
			float destinationRotationYTable[] = {std::numbers::pi_v<float> / 2.0f, std::numbers::pi_v<float> * 3.0f / 2.0f};

			// 状態に応じた目標角度を取得する
			float destinationRotationY = destinationRotationYTable[static_cast<int>(lrDirection_)];

			// 自キャラの角度を設定する
			worldTransform_.rotation_.y = EaseInOut(destinationRotationY, turnFirstRotationY_, turnTimer_ / kTimeTurn);
		}
	}

}

void Player::BehaviorAttackInitialize() {
	// カウンター初期化
	attackParameter_ = 0;

	velocity_ = {};

	// 溜めフェーズから始める
	attackPhase_ = AttackPhase::kAnticipation;
}

void Player::BehaviorAttackUpdate() {

	// 攻撃動作用の速度
	Vector3 velocity{};

	// のけぞり最大角度（ラジアン）
	const float kRecoilAngle = -std::numbers::pi_v<float> / kRecoilAngle_; // 約-15度

	// 予備動作
	attackParameter_ += 1;

	switch (attackPhase_) {
		// 溜め動作
	case AttackPhase::kAnticipation:
	default: {
		float t = static_cast<float>(attackParameter_) / kAnticipationTime;
		float tAttack = static_cast<float>(attackParameter_) / kAnticipationTime;
		worldTransform_.scale_.z = EaseOut(kAttackPreparation_InitialValue_Scale, kAttackPreparation_changeScaleZ, t);
		worldTransform_.scale_.y = EaseOut(kAttackPreparation_InitialValue_Scale, kAttackPreparation_changeScaleY, t);
		attackRecoilX_ = EaseOut(kAttackPreparation_InitialValue_Scale, kRecoilAngle, tAttack);

		// 前進動作へ移行
		if (attackParameter_ >= kAnticipationTime) {
			// 攻撃フェーズを前進動作に変更
			attackPhase_ = AttackPhase::kAction;
			attackParameter_ = 0; // カウンター初期化
		}
		break;
	}

		// 攻撃動作
	case AttackPhase::kAction: {

		attackRecoilX_ = kRecoilAngle;

		if (lrDirection_ == LRDirection::kRight) {
			velocity = {+attackVelocity.x, +attackVelocity.y, +attackVelocity.z};
		} else {
			velocity = {-attackVelocity.x, -attackVelocity.y, -attackVelocity.z};
		}

		// 攻撃の更新処理
		float t = static_cast<float>(attackParameter_) / kActionTime;
		worldTransform_.scale_.z = EaseOut(kAttack_InitialValue_ScaleZ, kAttack_changeScaleZ, t);
		worldTransform_.scale_.y = EaseIn(kAttack_InitialValue_ScaleY, kAttack_changeScaleY, t);
		// 前進動作へ移行
		if (attackParameter_ >= kActionTime) {
			// 攻撃フェーズを前進動作に変更
			attackPhase_ = AttackPhase::kRecovery;
			attackParameter_ = 0; // カウンター初期化
		}
	} break;

	// 余韻動作
	case AttackPhase::kRecovery: {

		// 攻撃の余韻処理
		float t = static_cast<float>(attackParameter_) / kRecoveryTime;
		float tAttack = static_cast<float>(attackParameter_) / kRecoveryTime;

		worldTransform_.scale_.z = EaseOut(kAttack_changeScaleZ, kAttack_changeScaleNone, t);
		worldTransform_.scale_.y = EaseOut(kAttack_changeScaleY, kAttack_changeScaleNone, t);
		attackRecoilX_ = EaseOut(kRecoilAngle, 0.0f, tAttack);

		// 通常行動に移行
		if (attackParameter_ >= kRecoveryTime) {
			behaviorRequest_ = Behavior::kRoot;
		}
		break;
	}
	}

	// 衝突情報を初期化
	CollisionMapInfo collisionMapInfo = {};
	collisionMapInfo.move = velocity;
	collisionMapInfo.landing = false;
	collisionMapInfo.wallContact = false;

	// マップ衝突チェック
	MapCollision(collisionMapInfo);
	// 移動
	// velocity_.x += kAcceleration;
	worldTransform_.translation_ += collisionMapInfo.move;

	// 既定の時間経過で攻撃終了して通常状態に戻す
	// if (attackParameter_ >= 60.0f) {
	//     // 通常行動に戻す
	//     behaviorRequest_ = Behavior::kRoot;
	// }

	worldTransformAttack_.translation_ = worldTransform_.translation_;
	worldTransformAttack_.rotation_ = worldTransform_.rotation_;

	if (attackPhase_ == AttackPhase::kAction) {
		isAttackHitBoxActive_ = true;
	} else {
		isAttackHitBoxActive_ = false;
	}
}

void Player::UpdateAttackHitBox() {

	if (!isAttackHitBoxActive_) {
		return;
	}

	// 向き
	Vector3 forward = (lrDirection_ == LRDirection::kRight) ? Vector3{1.0f, 0.0f, 0.0f} : Vector3{-1.0f, 0.0f, 0.0f};

	// 目の前に出す距離
	const float kOffsetX = kWidth / 2.0f + kAttackHitBoxOffsetX;

	Vector3 center = worldTransform_.translation_ + forward * kOffsetX;

	// 高さ（胴体〜顔）
	center.y += kHeight * kAttackHitBoxHeightOffsetRatio;

	attackHitBox_.min = {center.x - halfSize.x, center.y - halfSize.y, center.z - halfSize.z};
	attackHitBox_.max = center + halfSize;
}

bool Player::IsAttackHitActive() const { return isAttackHitBoxActive_; }

const AABB& Player::GetAttackAABB() const { return attackHitBox_; }

void Player::DisableAttackHit() { isAttackHitBoxActive_ = false; }

// 初期化
void Player::Initialize(Model* model, Model * modelAttack,Camera * camera, const Vector3& position) {

	assert(model);
	model_ = model;
	modelAttack_ = modelAttack;

	// ワールド変換の初期化
	worldTransform_.Initialize();
	worldTransform_.translation_ = position;

	// 初期回転
	worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;

	// ワールド変換攻撃の初期化
	worldTransformAttack_.Initialize();
	worldTransformAttack_.translation_ = worldTransform_.translation_;
	worldTransformAttack_.rotation_ = worldTransform_.rotation_;

	camera_ = camera;
}

// 移動
void Player::InputMove() {

	// キー入力の状態を保持する変数
	Input* input = Input::GetInstance();
	bool isRight = input->PushKey(DIK_D) || input->PushKey(DIK_RIGHT);
	bool isLeft = input->PushKey(DIK_A) || input->PushKey(DIK_LEFT);


	// ゴールしていない時
	if (!isGoalGet_) {

		if (onGround_) {
			accelerationValue = kAcceleration;
			attenuationValue = kGroundDeceleration;
		} else {
			accelerationValue = kAccelerationOnSky;
			attenuationValue = kAirDeceleration;
		}



		// =========================
		// 移動入力
		// =========================
		if (isRight || isLeft) {
			// 左右加速
			Vector3 acceleration = {};
			if (isRight) {
				// 左移動中の右入力
				if (velocity_.x < 0.0f) {
					// 速度と逆方向に入力中は急ブレーキ
					velocity_.x *= (1.0f - attenuationValue);
				}

				// 移動
				acceleration.x += accelerationValue;

				// 左右状態切り替え
				if (lrDirection_ != LRDirection::kRight) {
					lrDirection_ = LRDirection::kRight;
					// 旋回開始時の角度を記録する
					turnFirstRotationY_ = worldTransform_.rotation_.y;
					// 旋回タイマーに時間を設定する
					turnTimer_ = kTimeTurn;
				}

			} else if (isLeft) {

				// 右移動中の左入力
				if (velocity_.x > 0.0f) {
					// 速度と逆方向に入力中は急ブレーキ
					velocity_.x *= (1.0f - attenuationValue);
				}
				// 移動
				acceleration.x -= accelerationValue;

				// 左右状態切り替え
				if (lrDirection_ != LRDirection::kLeft) {
					lrDirection_ = LRDirection::kLeft;
					// 旋回開始時の角度を記録する
					turnFirstRotationY_ = worldTransform_.rotation_.y;
					// 旋回タイマーに時間を設定する
					turnTimer_ = kTimeTurn;
				}
			}

			// 加速/減速
			velocity_ += acceleration;

			// 最大速度の制限
			velocity_.x = std::clamp(velocity_.x, -kLimitRunSpeed, kLimitRunSpeed);

		} else {

			// 移動入力をしてない場合は減衰させる
			velocity_.x *= (1.0f - attenuationValue);
		}

		// 接地状態
		if (onGround_) {

			// =========================
			// ジャンプ入力　地上時
			// =========================
			if (Input::GetInstance()->PushKey(DIK_UP) || Input::GetInstance()->PushKey(DIK_W) && onGround_) {
				// ジャンプ初速
				velocity_.y +=  kJumpAcceleration * kTimeScale;
			}

		} else {
			// =========================
			// 空中にいる時
			// ========================


			// 毎フレーム処理（タイマー減少）
			if (airJumpLagTimer > 0) {
				airJumpLagTimer--;
			}

			// =========================
			// 落下中の制御
			// =========================

			// 落下速度
			velocity_ += Vector3(0.0f, -kGravityAcceleration * kTimeScale, 0.0f);
			// 落下速度の制限
			velocity_.y = std::max(velocity_.y, -kLimitFallSpeed / kFallSpeedRatio);
		}

		if (turnTimer_ <= 0.0f) {

			if (Input::GetInstance()->PushKey(DIK_SPACE)) {
				// 攻撃ビヘイビアをリクエスト
				behaviorRequest_ = Behavior::kAttack;
			}
		}
		baseRotationX_ = worldTransform_.rotation_.x;
	} else {
		// ゴールした時の重力を無効化する
		velocity_ = velocityZero_;
	}
}

// 衝突判定
void Player::MapCollision(CollisionMapInfo& info) {

	MapCollisionUp(info);
	MapCollisionDown(info);
	MapCollisionRight(info);
	MapCollisionLeft(info);
}

// 上の衝突判定
void Player::MapCollisionUp(CollisionMapInfo& info) {

	// 上昇あり?
	if (info.move.y <= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, knumCorner> positionsNew;

	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;

	// 真上の当たり判定を行う
	bool hit = false;

	// 左上点の当たり判定の設定
	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex + 1);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	// 右上点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex + 1);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	if (hit) {
		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, +kHeight / 2.0f, 0));
		if (indexSetNow.yIndex != indexSet.yIndex) {
			// めり込みを排除する方向に移動量を設定する
			indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, +kHeight / 2.0f, 0));
			// めり込み先のブロック
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.y = std::max(0.0f, rect.bottom - worldTransform_.translation_.y - (kHeight / 2.0f + kBlank));
			info.ceilingCollisionFlag = true;
		}
	}
}

// 下の衝突判定
void Player::MapCollisionDown(CollisionMapInfo& info) {
	// 下降あり?
	if (info.move.y >= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, knumCorner> positionsNew;

	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;

	// 真下の当たり判定を行う
	bool hit = false;

	// 左下点の当たり判定の設定
	MapChipField::IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex - 1);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	// 右下点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex - 1);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, -kHeight / 2.0f, 0));
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, -kHeight / 2.0f, 0));
		if (indexSetNow.yIndex != indexSet.yIndex) {

			// めり込み先のブロック
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.y = std::min(0.0f, rect.top - worldTransform_.translation_.y + (kHeight / 2.0f + kBlank));
			info.landing = true;
		}
	}
}

// 接地処理
void Player::isGround(const CollisionMapInfo& info) {

	info;
	// ゴールしていない時
	if (!isGoalGet_) {

		if (onGround_) {
			// 地面に接地しているときの処理
			if (velocity_.y > 0.0f) {
				onGround_ = false;
			} else {
				// =========================
				// 落下判定
				// =========================
				// 02_08スライド19枚目(このelseブロック全部)
				std::array<Vector3, knumCorner> positionsNew;

				for (uint32_t i = 0; i < positionsNew.size(); ++i) {
					positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
				}

				MapChipType mapChipType;
				// 真下の当たり判定
				bool hit = false;
				// 左下点の判定
				MapChipField::IndexSet indexSet;
				indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom] + Vector3(0, -kGroundSearchHeight, 0));
				mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
				if (mapChipType == MapChipType::kBlock) {
					hit = true;
				}

				// 右下点の判定
				indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom] + Vector3(0, -kGroundSearchHeight, 0));
				mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
				if (mapChipType == MapChipType::kBlock) {
					hit = true;
				}

				// 落下なら空中状態に切り替え
				if (!hit) {
					onGround_ = false;
				}
			}

		} else {
			// 地面から離れているとき
			if (info.landing) {
				// 着地状態に切り替える
				onGround_ = true;
				// 着地時にX速度を減衰
				velocity_.x *= (1.0f - kAttenuationLanding);
				// Y速度を0にする
				velocity_.y = 0.0f;
			}
		}
	}
}

// 壁に当たったか
void Player::isWall(const CollisionMapInfo& info) {

	if (info.wallContact) {
		velocity_.x *= (1.0f - kAttenuationWall);
	}
}

// 右の衝突判定
void Player::MapCollisionRight(CollisionMapInfo& info) {
	// 右移動あり?
	if (info.move.x <= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, knumCorner> positionsNew;

	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;

	// 右の当たり判定を行う
	bool hit = false;

	MapChipField::IndexSet indexSet;

	// 右上点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex - 1, indexSet.yIndex);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	// 右下点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex - 1, indexSet.yIndex);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	if (hit) {
		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(+kWidth / 2.0f, 0, 0));
		if (indexSetNow.xIndex != indexSet.xIndex) {
			// めり込みを排除する方向に移動量を設定する
			indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(+kWidth / 2.0f, 0, 0));
			// めり込み先のブロック
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.x = std::max(0.0f, rect.left - worldTransform_.translation_.x - (kWidth / 2.0f + kBlank));
			info.wallContact = true;
		}
	}
}

// 左の衝突判定
void Player::MapCollisionLeft(CollisionMapInfo& info) {
	// 左移動あり?
	if (info.move.x >= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, knumCorner> positionsNew;

	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	MapChipType mapChipTypeNext;

	// 右の当たり判定を行う
	bool hit = false;

	MapChipField::IndexSet indexSet;

	// 左上点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + 1, indexSet.yIndex);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}
	// 左下点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + 1, indexSet.yIndex);
	// 隣接セルがともにブロックであればヒット
	if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock) {
		hit = true;
	}

	if (hit) {
		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(-kWidth / 2.0f, 0, 0));
		if (indexSetNow.xIndex != indexSet.xIndex) {
			// めり込みを排除する方向に移動量を設定する
			indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(-kWidth / 2.0f, 0, 0));
			// めり込み先のブロック
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.x = std::max(0.0f, rect.right - worldTransform_.translation_.x - (kWidth / 2.0f + kBlank));
			info.wallContact = true;
		}
	}
}

// 指定した角の座標計算
Vector3 Player::CornerPosition(const Vector3& center, Corner corner) {

	Vector3 offsetTable[] = {
	    {+kWidth / 2.0f, -kHeight / 2.0f, 0}, //  kRightBottom
	    {-kWidth / 2.0f, -kHeight / 2.0f, 0}, //  kLeftBottom
	    {+kWidth / 2.0f, +kHeight / 2.0f, 0}, //  kRightTop
	    {-kWidth / 2.0f, +kHeight / 2.0f, 0}  //  kLeftTop
	};

	return center + offsetTable[static_cast<uint32_t>(corner)];
}

// 描画
void Player::Draw() {

	// モデル描画
	model_->Draw(worldTransform_, *camera_);

	// 攻撃エフェクト描画
	if (behavior_ == Behavior::kAttack) {

		switch (attackPhase_) {
			// 溜め動作
		case AttackPhase::kAnticipation:
		default:
			// 攻撃フェーズが溜め動作の時は、攻撃エフェクトを描画しない
			break;

		// 攻撃動作
		case AttackPhase::kAction:
		// 余韻動作
		case AttackPhase::kRecovery:
			modelAttack_->Draw(worldTransformAttack_, *camera_);
			break;
		}
	}
}

AABB Player::GetAABB() {

	Vector3 worldPos = GetWorldPosition(worldTransform_);

	AABB aabb;

	aabb.min = {worldPos.x - kWidth / 2.0f, worldPos.y - kHeight / 2.0f, worldPos.z - kWidth / 2.0f};
	aabb.max = {worldPos.x + kWidth / 2.0f, worldPos.y + kHeight / 2.0f, worldPos.z + kWidth / 2.0f};

	return aabb;
}

void Player::OnCollisionGoal(const Goal* goal) {
	(void)goal;
	// キーフラグを立てる
	isGoalGet_ = true;
	// ゴールに触れた時にプレイヤーは動かないようにする
	velocity_.x = 0.0f;
}

// 敵との衝突処理
void Player::OnCollisionEnemy(const Enemy* enemy) {
	(void)enemy;

	if (IsAttack()) {
		return;
	}
	// デスフラグを立てる
	isDeath_ = true;
}

void Player::OnCollisionCoin(const Coin* coin) {
	(void)coin;
	// コインゲットフラグを立てる
	isCoinGet_ = true;
}

void Player::OnCollisionLava(const Lava* lava) {
	(void)lava;
	isDeath_ = true;
}
