#include "stdafx.h"
#include "QuaternionCamera.h"
#include "Utility/ProfileUtlity.h"
#include <cmath>
#include <numbers>
float EaseOutQuart(float _x)
{
	return 1 - std::powf(1 - _x, 4);
}
float EaseOutSine(float _x)
{
	return std::sinf((_x * std::numbers::pi) / 2);
}

mtgb::QuaternionCamera::QuaternionCamera(EntityId _ownId, EntityId _targetEntityId)
	: GameObject(_ownId)
	, pTransform_ { Component<Transform>() }
	, pTargetTransform_ { &Transform::Get(_targetEntityId) }
	, pTargetRigidBody_ { &RigidBody::Get(_targetEntityId) }
	, lookAtPositionOffset_ { Vector3 { 0, 2, 0 } }
	, rotationSpeedDegPerSec_ { 60.0f }
	, distance_ { 8.0f }
	, inputType_ { InputType::JOYPAD }
	, minPitchAngleDeg_ { -5.0f }
	, maxPitchAngleDeg_ { 80.0f }
	, cameraEasedProgress_ { 0.01f }
	, lerpSpeedOnJumping_ { 0.1f }
	, lerpSpeedOnDescending_ { 0.1f }
	, lerpSpeedOnGrounded_ { 0.3f }
	, lerpProgress_ { 0.0f }
	, wasGrounded_ { false }
	, isGrounded_ { false }
	, lerpSpeed_ { 0.1f }
{
	name_					= "Camera";
	pTransform_->position	= { 0.0f, 0.0f, 0.0f };
	rotationSpeedDegPerSec_ = ProfileInt::Load().Section("GAME").Param("CameraSpeed").InitValue(60).Get();
}

mtgb::QuaternionCamera::~QuaternionCamera()
{
	ProfileInt::Load().Section("Game").Param("CameraSpeed").Write(static_cast<int>(rotationSpeedDegPerSec_));
}

void mtgb::QuaternionCamera::Update()
{
	wasGrounded_ = isGrounded_;
	isGrounded_	 = pTargetRigidBody_->isGround_;

	UpdateLerpSpeed();
	Vector3 movement;
	Vector3 mouseAxis = InputQuery::GetMouseAxis();
	if (mouseAxis.Size() != 0.0f)
	{
		movement.x = mouseAxis.y;
		movement.y = mouseAxis.x;
	}

	Vector2F stickAxis = InputQuery::GetAxis(StickType::RIGHT);
	if (stickAxis.Size() != 0.0f)
	{
		movement.x = stickAxis.y;
		movement.y = stickAxis.x;
	}

	Quaternion& rotate		= pTransform_->rotate;
	Quaternion worldRotateY = Quaternion::AngleAxis(
		DirectX::XMConvertToRadians(rotationSpeedDegPerSec_ * Time::DeltaTimeF() * movement.y),
		Vector3::Up()
	);
	// カメラのローカル座標系でのRight軸
	Vector3 localRight = DirectX::XMVector3Rotate(Vector3::Right(), rotate.v);

	// カメラの右方向を軸に回転
	Quaternion localRotateX = Quaternion::AngleAxis(
		DirectX::XMConvertToRadians(rotationSpeedDegPerSec_ * Time::DeltaTimeF() * movement.x),
		localRight
	);

	// 回転を計算
	Quaternion testRotate = rotate * localRotateX * worldRotateY;
	Vector3 testForward	  = DirectX::XMVector3Rotate(Vector3::Forward(), testRotate.v);

	// 制限角度
	float testPitch	  = asinf(-testForward.y);
	float maxPitchRad = DirectX::XMConvertToRadians(maxPitchAngleDeg_);
	float minPitchRad = DirectX::XMConvertToRadians(minPitchAngleDeg_);

	// ピッチ(DirectXでのX軸)角度が制限範囲内なら回転を適用
	if (testPitch <= maxPitchRad && testPitch >= minPitchRad)
	{
		rotate = testRotate;
	}
	else
	{
		// 制限を超えているので、ヨー(DirectXでのY軸)回転のみ適用
		rotate *= worldRotateY;
	}

	lookAtPos_.x = pTargetTransform_->position.x;
	lookAtPos_.y = Mathf::Lerp(lookAtPos_.y, cameraDestY_, cameraEasedProgress_);
	lookAtPos_.z = pTargetTransform_->position.z;

	Vector3 toTargetDir	  = DirectX::XMVector3Rotate(Vector3::Forward(), rotate.v);
	pTransform_->position = lookAtPos_ - (toTargetDir * distance_) + lookAtPositionOffset_;
}

void mtgb::QuaternionCamera::UpdateLerpSpeed()
{
	if (wasGrounded_ == true && isGrounded_ == false)
	{
		cameraEasedProgress_ = 0.0f;
		lerpProgress_		 = 0.0f;
	}
	//
	// 現在のカメラ速度から、目標のカメラ速度へ補間する
	//

	// 目標値
	float destSpeed = cameraEasedProgress_;
	cameraDestY_	= pTargetTransform_->position.y;
	// 接地時
	if (isGrounded_)
	{
		destSpeed = lerpSpeedOnGrounded_;
		lerpProgress_ += lerpSpeed_ * Time::DeltaTimeF();
		float t				 = EaseOutSine(lerpProgress_);
		cameraEasedProgress_ = Mathf::Lerp(cameraEasedProgress_, destSpeed, t);
	}
	// 接地していない時
	else
	{
		Vector3 velocity = pTargetRigidBody_->velocity_;

		// 上昇中
		if (velocity.y > 0.0f)
		{
			destSpeed = lerpSpeedOnJumping_;
		}
		// 降下中
		else
		{
			destSpeed = lerpSpeedOnDescending_;
		}
		cameraEasedProgress_ += destSpeed * Time::DeltaTimeF();
	}
}
