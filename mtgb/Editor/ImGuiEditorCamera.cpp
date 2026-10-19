#include "ImGui/imgui_impl_win32.h"
#include "ImGui/imgui_internal.h"

#include "ImGui/ImGuizmo.h"
#include "ImGuiEditorCamera.h"
#include "Core/Game.h"
#include "Core/GameObject/GameObject.h"
#include "Components/Transform/Transform.h"
#include "Core/SceneSystem.h"
#include "Input/InputData.h"
#include "Camera/CameraSystem.h"
#include "Core/Time/GameTime.h"
#include "Components/Collider/ColliderCP.h"
#include "Editor/ImGuiUtil.h"
#include "EventManager.h"
#include "GameObjectSelectionEvent.h"
#include "MTImGui.h"
#include "ImGuiRenderer.h"
#include <cmath>
#include <algorithm>
#include "Debug.h"
#include <d3d11.h>
#include "Math/Mathf.h"
#include "Math/QuatToEuler.h"
#include "Window/Screen.h"
#include "ImGuiEditor.h"
#include "Input/InputQuery.h"
using namespace mtgb::ImGuiUtil;

const char* ShowState(mtgb::CameraOperation _cameraOperation);

namespace
{
	const mtgb::Vector3 INIT_POS { 0, 15, -23 };
	const mtgb::Vector3 INIT_ANGLE { 0.25, 0, 0 };

	bool UsingImGuizmo()
	{
		// トランスフォームギズモ、ビューギズモのいずれかが使われているか?
		return ImGuizmo::IsUsingAny() || ImGuizmo::IsUsingViewManipulate();
	}
} // namespace
mtgb::ImGuiEditorCamera::ImGuiEditorCamera()
	: ImGuiShowable { "EditorCamera", ShowType::EDITOR, INVALID_ENTITY, ImGuiShowable::Scope::GLOBAL }
	, hCamera_ { INVALID_ENTITY }
	, rotateSensitivity_ { 1.0f }
	, moveSpeed_ { 10.0f }
	, frameSelectedDistanceScale_ { 1.2f }
	, mouseDownInWindow_ { false }
	, dragging_ { false }
	, dragRect_ {}
	, rectFrameColor_ { IM_COL32(0, 0, 150, 255) }
	, rectFillColor_ { IM_COL32(0, 0, 100, 50) }
	, dragThresholdMovement_ { 1.0f }
	, selectionMode_ { SelectionMode::REPLACE }
{
	distance_	= 10.0f;
	orbitSpeed_ = 1.0f;

	windowName_ = MTImGui::GetName(ShowType::SCENE_VIEW);

	// Dolly
	sCameraOperation_
		.OnUpdate(
			CameraOperation::DOLLY,
			[this]
			{
				DoDolly();
			}
		)
		.RegisterTransition(
			CameraOperation::DOLLY,
			CameraOperation::TRACK,
			[]()
			{
				return (InputQuery::GetMouse(MouseButton::MIDDLE) == false);
			}
		);

	// Orbit
	sCameraOperation_
		.OnUpdate(
			CameraOperation::ORBIT,
			[this]
			{
				DoOrbit();
			}
		)
		.RegisterTransition(
			CameraOperation::ORBIT,
			CameraOperation::TRACK,
			[]()
			{
				return (InputQuery::GetKey(KeyCode::LEFT_MENU) == false);
			}
		);

	// Pan
	sCameraOperation_
		.OnUpdate(
			CameraOperation::PAN,
			[this]
			{
				DoPan();
			}
		)
		.RegisterTransition(
			CameraOperation::PAN,
			CameraOperation::TRACK,
			[]()
			{
				return (InputQuery::GetMouse(MouseButton::RIGHT) == false);
			}
		);

	// Track
	sCameraOperation_
		.OnUpdate(
			CameraOperation::TRACK,
			[this]
			{
				if (IsMouseInWindow(windowName_.c_str()) == false)
				{
					mouseDownInWindow_ = false;
					dragging_		   = false;
					return;
				}

				DoTrack();
				if (InputQuery::GetMouseDown(MouseButton::LEFT))
				{
					if (UsingImGuizmo() == false)
					{
						SelectGameObject();
					}
				}
				if (InputQuery::GetMouse(MouseButton::LEFT) && InputQuery::GetKey(KeyCode::LEFT_SHIFT) &&
					Game::System<ImGuiEditor>().GetOperation() == ImGuizmo::OPERATION::TRANSLATE && ImGuizmo::IsUsing())
				{
					SurfaceSnap();
				}

				ProcessDrag();
			}
		)
		.RegisterTransition(
			CameraOperation::TRACK,
			CameraOperation::PAN,
			[this]()
			{
				return InputQuery::GetMouse(MouseButton::RIGHT) && IsMouseInWindow(windowName_.c_str());
			}
		)
		.RegisterTransition(
			CameraOperation::TRACK,
			CameraOperation::ORBIT,
			[this]()
			{
				return InputQuery::GetKey(KeyCode::LEFT_MENU) && IsMouseInWindow(windowName_.c_str());
			}
		)
		.RegisterTransition(
			CameraOperation::TRACK,
			CameraOperation::DOLLY,
			[this]()
			{
				return InputQuery::GetMouse(MouseButton::MIDDLE) && IsMouseInWindow(windowName_.c_str());
			}
		);
}

mtgb::ImGuiEditorCamera::~ImGuiEditorCamera() {}

void mtgb::ImGuiEditorCamera::ShowImGui()
{
	PropertyDisplayRegistry::Instance().ShowProperty(&pCameraTransform_->position, "cameraPos");
	PropertyDisplayRegistry::Instance().ShowProperty(&pCameraTransform_->rotate, "cameraRot");
	PropertyDisplayRegistry::Instance().ShowProperty(&dragRect_, "dragRect");
	PropertyDisplayRegistry::Instance().ShowProperty(&pivotPos_, "pivot");
	ImGui::InputFloat4("Quat", pCameraTransform_->rotate.f);

	ImGui::InputFloat("AngleX", &polarAngleRad_);
	ImGui::InputFloat("distance", &distance_);
	ImGui::InputFloat("AngleY", &azimuthalAngleRad_);
	ImGui::Checkbox("drag", &dragging_);

	const char* statName = ShowState(sCameraOperation_.Current());
	ImGui::LabelText("State", "%s", statName);
	Vector3 euler = QuatToEuler(pCameraTransform_->rotate);
	PropertyDisplayRegistry::Instance().ShowProperty(&euler, "euler");

	ImVec2 mousePos = ImGui::GetMousePos();
	auto window		= ImGui::GetCurrentWindow();
	ImRect workRect = window->WorkRect;
	ImVec2 workPos	= workRect.Min;
	ImGui::Text("mousePos (%f,%f)", mousePos.x, mousePos.y);
	ImGui::Text("workRectMin (%f,%f)", workPos.x, workPos.y);
}

void mtgb::ImGuiEditorCamera::Initialize() {}

void mtgb::ImGuiEditorCamera::SetCamera()
{
	Game::System<CameraSystem>().SetDrawCamera(hCamera_);
}

void mtgb::ImGuiEditorCamera::Update()
{
	// ImGuiウィンドウがアクティブな場合
	if (ImGui::IsWindowFocused(ImGuiFocusedFlags_AnyWindow))
	{
		// カメラを動かす
		sCameraOperation_.Update();
		CameraOperation operation;
		if (sCameraOperation_.TryGetNextState(operation))
		{
			sCameraOperation_.Change(operation);
		}
	}

	// カメラの姿勢を、球面座標系の値に変換していく

	if (pCameraTransform_ == nullptr)
		return;

	// カメラの正面方向を計算
	DirectX::XMVECTOR forward		= DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
	DirectX::XMVECTOR rotatedVector = DirectX::XMVector3Rotate(forward, pCameraTransform_->rotate);

	// 球面座標系に変換
	Mathf::SphericalCoord coord = Mathf::CartesianToSpherical(DirectX::XMVector4Normalize(rotatedVector));
	polarAngleRad_				= coord.theta;
	azimuthalAngleRad_			= coord.phi;
	polarAngleRad_				= std::clamp(polarAngleRad_, minPolarAngleRad_, maxPolarAngleRad_);
}

void mtgb::ImGuiEditorCamera::CreateCamera()
{
	// カメラに使うGameObject作成
	GameObject* pCamera = new GameObject(GameObjectBuilder()
											 .SetPosition(INIT_POS)
											 .SetRotate(Quaternion::Euler(INIT_ANGLE))
											 .SetName("EditorCamera")
											 .Build());
	pCamera->status_.BeginEdit().Off(GameObject::Status::isInspectable);

	// シーンに登録
	Game::System<SceneSystem>().GetActiveScene()->RegisterGameObject(pCamera);

	// Transformをアタッチ
	pCameraTransform_ = &Game::System<TransformCP>().Get(pCamera->GetEntityId());
	// Transformをカメラとして登録
	hCamera_ = Game::System<CameraSystem>().RegisterDrawCamera(pCameraTransform_);

	// 初期角度を設定
	polarAngleRad_	   = DirectX::XMConvertToRadians(INIT_ANGLE.x + 90.0f);
	azimuthalAngleRad_ = DirectX::XMConvertToRadians(INIT_ANGLE.y + 90.0f);
}

void mtgb::ImGuiEditorCamera::FrameSelected(std::span<EntityId> _ids)
{
	if (_ids.empty())
		return;
	using namespace DirectX;
	std::vector<BoundingBox> aabbs;
	for (auto id : _ids)
	{
		if (id == INVALID_ENTITY)
			continue;

		Collider* pCollider = nullptr;
		Game::System<ColliderCP>().TryGet(pCollider, id);
		if (pCollider == nullptr)
			continue;

		// バウンディングボックスを作成

		// 球の場合
		if (pCollider->colliderType_ == ColliderType::TYPE_SPHERE)
		{
			BoundingBox aabb;
			BoundingBox::CreateFromSphere(aabb, pCollider->GetBoundingSphere());
			aabbs.push_back(aabb);
		}
		// AABBの場合
		else if (pCollider->colliderType_ == ColliderType::TYPE_AABB)
		{
			aabbs.push_back(pCollider->GetAABB());
		}
		// OBBの場合
		else if (pCollider->colliderType_ == ColliderType::TYPE_OBB)
		{
			BoundingOrientedBox obb = pCollider->GetOBB();
			BoundingBox aabb(obb.Center, obb.Extents);
			aabbs.push_back(aabb);
		}
	}

	// バウンディングボックスの個数が0の場合、return
	if (aabbs.empty())
		return;

	// マージ結果を入れるバウンディングボックス
	BoundingBox mergedAABB;

	// 全ての選択バウンディングボックスをマージ
	mergedAABB = aabbs.front();
	for (int i = 1; i < aabbs.size(); i++)
	{
		BoundingBox::CreateMerged(mergedAABB, mergedAABB, aabbs[i]);
	}

	// カメラの位置を計算していく

	// AABBのXYZ軸の中から一番大きな値を基準に計算していく
	Vector3 extents = mergedAABB.Extents;
	float radius	= (std::max)({ extents.x, extents.y, extents.z });
	// 対象を画面に収めるために必要な距離を計算
	float fovRad	   = DirectX::XMConvertToRadians(Game::System<CameraSystem>().GetFov());
	float baseDistance = radius / std::sinf(fovRad / 2.0f);
	// 倍率をかけた最終的なカメラ距離
	float distance = baseDistance * frameSelectedDistanceScale_;

	// カメラの位置を設定
	Vector3 center				= mergedAABB.Center;
	pCameraTransform_->position = center + pCameraTransform_->Back() * distance;
	// ピボットの位置、ピボットまでの距離
	pivotPos_ = center;
	distance_ = distance;
}

void mtgb::ImGuiEditorCamera::DoDolly()
{
	Vector3 mouseMove = InputQuery::GetMouseMove();
	if (mouseMove.Size() != 0)
	{
		// カメラの右、上ベクトル
		Vector3 right = pCameraTransform_->Right();
		Vector3 up	  = pCameraTransform_->Up();

		// 移動量を合成
		Vector3 move = right * -mouseMove.x + up * mouseMove.y;

		pCameraTransform_->position += move * moveSpeed_ * Time::DeltaTimeF();
		pivotPos_ = pCameraTransform_->position + pCameraTransform_->Forward() * distance_;
	}
}

void mtgb::ImGuiEditorCamera::DoPan()
{
	Vector3 mouseMove = InputQuery::GetMouseMove();
	if (mouseMove.Size() != 0)
	{
		// マウス移動量を角度に変換
		azimuthalAngleRad_ -= mouseMove.x * rotateSensitivity_ * Time::DeltaTimeF(); // 水平角度

		polarAngleRad_ += mouseMove.y * rotateSensitivity_ * Time::DeltaTimeF(); // 鉛直角度

		// 鉛直角度を制限
		polarAngleRad_ = std::clamp(polarAngleRad_, minPolarAngleRad_, maxPolarAngleRad_);

		MoveCameraOnTheSpot();
		pivotPos_ = pCameraTransform_->position + pCameraTransform_->Forward() * distance_;
	}
}

void mtgb::ImGuiEditorCamera::DoTrack()
{
	const float TRACK_FACTOR = 0.15f;
	Vector3 mouseMove		 = InputQuery::GetMouseMove();
	if (mouseMove.z != 0.0f)
	{
		Vector3 forward = pCameraTransform_->Forward();

		float dir = 0.0f;
		if (mouseMove.z > 0.0f)
		{
			distance_ *= (1.0f - TRACK_FACTOR);
		}
		else
		{
			distance_ *= (1.0f + TRACK_FACTOR);
		}

		if (distance_ < MIN_DISTANCE_TO_PIVOT)
		{
			distance_ = MIN_DISTANCE_TO_PIVOT;
		}
		pCameraTransform_->position = pivotPos_ - (pCameraTransform_->Forward() * distance_);
	}
}

void mtgb::ImGuiEditorCamera::MoveCameraOnTheSpot()
{
	// ref:https://ja.wikipedia.org/wiki/%E7%90%83%E9%9D%A2%E5%BA%A7%E6%A8%99%E7%B3%BB

	// θ (polar angle) : 鉛直方向
	float theta = polarAngleRad_;

	// φ (azimuthal angle): 水平方向
	float phi = azimuthalAngleRad_;

	// 回転中心からのオフセット
	Vector3 offset;

	// 変換
	offset.x = sinf(theta) * cos(phi);
	offset.y = cos(theta);
	offset.z = sin(theta) * sin(phi);

	// その場回転の時はoffsetの方向を向く
	pCameraTransform_->rotate = Quaternion::LookRotation(offset, Vector3::Up());
	pCameraTransform_->Compute();
}

void mtgb::ImGuiEditorCamera::SelectGameObject()
{
	Vector3 origin, end, vec;
	Matrix4x4 proj, view;
	const CameraSystem& cameraSystem = Game::System<CameraSystem>();
	cameraSystem.GetProjMatrix(&proj);
	cameraSystem.GetViewMatrix(&view);

	Vector2 sceneViewPos = Game::System<ImGuiRenderer>().GetSceneViewPos();

	ImGuiUtil::GetMouseRay(
		origin,
		end,
		proj,
		view,
		Game::System<ImGuiRenderer>().GetViewport(),
		{ sceneViewPos.x, sceneViewPos.y }
	);

	vec = end - origin;
	Vector3 direction = vec.Normalize();

	float distance			   = cameraSystem.GetFar() - cameraSystem.GetNear();

	Intersection::RaycastInfo info;
	EntityId hitEntityId = Game::System<ColliderCP>().RayCastHitAll(origin, direction, distance, &info);
	if (hitEntityId != INVALID_ENTITY)
	{
		hasTarget_ = true;
		bool hitEntityAlreadySelected = Game::System<ImGuiEditor>().IsSelected(hitEntityId);
		// ヒットしたオブジェクトが既に選択されている場合
		if (hitEntityAlreadySelected)
		{
			// 選択解除イベント
			mtgb::GameObjectDeselectedEvent event { .entityIds { hitEntityId } };
			Game::System<EventManager>().GetEvent<mtgb::GameObjectDeselectedEvent>().Invoke(event);
		}
		// ヒットしたオブジェクトが選択されていない場合
		else
		{
			// 選択イベント
			mtgb::GameObjectSelectedEvent event { .entityIds = { hitEntityId }, .selectionMode = SelectionMode::REPLACE };
			if (InputQuery::GetKey(KeyCode::LEFT_CONTROL))
			{
				event.selectionMode = SelectionMode::ADD;
			}
			Game::System<EventManager>().GetEvent<mtgb::GameObjectSelectedEvent>().Invoke(event);
		}
	}
	// 何にもヒットしなかった場合
	else
	{
		// 全選択解除イベント
		hasTarget_ = false;
		Game::System<EventManager>().GetEvent<mtgb::SelectionClearedEvent>().Invoke(SelectionClearedEvent {});
	}
}

void mtgb::ImGuiEditorCamera::ProcessDrag()
{
	Vector2 sceneViewPos = Game::System<ImGuiRenderer>().GetSceneViewPos();
	windowPos_.x		 = sceneViewPos.x;
	windowPos_.y		 = sceneViewPos.y;

	// マウスを押下した瞬間
	if (InputQuery::GetMouseDown(MouseButton::LEFT) && IsMouseInWindow(windowName_.c_str()) && UsingImGuizmo() == false)
	{
		mouseDownInWindow_ = true;

		// 選択範囲の始点を記録する
		ImVec2 mousePos = ImGui::GetMousePos();
		Vector2F mousePosInSceneView { mousePos.x - windowPos_.x, mousePos.y - windowPos_.y };
		dragRect_.point	 = mousePosInSceneView;
		dragRect_.size.x = 0.0f;
		dragRect_.size.y = 0.0f;
	}

	// マウスを押下している、ギズモを操作していない場合
	if (InputQuery::GetMouse(MouseButton::LEFT) && IsMouseInWindow(windowName_.c_str()) && UsingImGuizmo() == false &&
		mouseDownInWindow_)
	{
		ImVec2 mousePos = ImGui::GetMousePos();
		Vector2F mousePosInSceneView { mousePos.x - windowPos_.x, mousePos.y - windowPos_.y };
		// 押下した際の座標と現在の座標で矩形を作成
		dragRect_ = RectF::FromLine(dragRect_.point, mousePosInSceneView);

		float movementX = std::abs(dragRect_.size.x);
		float movementY = std::abs(dragRect_.size.y);
		// 矩形のサイズが閾値を超えたら、ドラッグ状態にする
		if (movementX > dragThresholdMovement_ && movementY > dragThresholdMovement_)
		{
			dragging_ = true;
		}
	}
	if (dragging_)
	{
		// 選択範囲を描画
		MTImGui::DirectShow(
			[this]()
			{
				Vector2F begin = dragRect_.GetBegin();
				Vector2F end   = dragRect_.GetEnd();

				ImVec2 minPoint(begin.x, begin.y);
				ImVec2 maxPoint(end.x, end.y);

				// 矩形の中身を描画
				ImGui::GetWindowDrawList()->AddRectFilled(minPoint + windowPos_, maxPoint + windowPos_, rectFillColor_);
				// 矩形の枠を描画
				ImGui::GetWindowDrawList()->AddRect(minPoint + windowPos_, maxPoint + windowPos_, rectFrameColor_);
			},
			"",
			ShowType::SCENE_VIEW
		);
	}

	// マウスを離したとき
	if (InputQuery::GetMouseUp(MouseButton::LEFT) && UsingImGuizmo() == false && mouseDownInWindow_)
	{
		// ドラッグしているなら、範囲選択
		if (dragging_)
		{
			RectSelect();
		}
		// 範囲選択の状態をリセット
		dragging_		   = false;
		mouseDownInWindow_ = false;
	}
}

void mtgb::ImGuiEditorCamera::RectSelect()
{
	using namespace DirectX;
	// REF: 透視投影行列の式 https: // marina.sys.wakayama-u.ac.jp/~tokoi/?date=20090907

	Vector2F windowPosVec2 = Vector2F(windowPos_.x, windowPos_.y);
	Vector2F begin		   = dragRect_.GetBegin();
	Vector2F end		   = dragRect_.GetEnd();
	auto viewport		   = Game::System<ImGuiRenderer>().GetViewport();
	const Vector2Int SCREEN_SIZE { Game::System<Screen>().GetSize() };
	float viewW = viewport.Width;
	float viewH = viewport.Height;

	// 選択範囲(スクリーン座標)をNDCに変換する
	float x0 = 2.0f * (begin.x / viewW) - 1.0f;
	float x1 = 2.0f * (end.x / viewW) - 1.0f;
	float y0 = 1.0f - 2.0f * (begin.y / viewH);
	float y1 = 1.0f - 2.0f * (end.y / viewH);

	CameraSystem& cameraSystem = Game::System<CameraSystem>();
	float nearZ				   = cameraSystem.GetNear();
	float farZ				   = cameraSystem.GetFar();
	float fov				   = XMConvertToRadians(cameraSystem.GetFov());
	float aspect			   = viewW / viewH;
	float tanHalfY			   = std::tanf(fov * 0.5f);
	float tanHalfX			   = tanHalfY * aspect;

	// 選択範囲の矩形を、ニアクリップ平面に射影した値を求める

	// 画面全体のニアクリップ平面の幅/高さを求める
	float halfWidth	 = nearZ * tanHalfX;
	float halfHeight = nearZ * tanHalfY;

	// 幅、高さを選択範囲にクリッピングする
	float left	 = halfWidth * x0;
	float right	 = halfWidth * x1;
	float top	 = halfHeight * y0;
	float bottom = halfHeight * y1;

	// 透視投影行列を作成
	XMMATRIX projMat = XMMatrixPerspectiveOffCenterLH(left, right, bottom, top, nearZ, farZ);
	// 視錐台作成
	BoundingFrustum frustum(projMat);
	// カメラの座標、姿勢に変換
	frustum.Transform(frustum, 1.0f, pCameraTransform_->rotate, pCameraTransform_->position);

	// 全ゲームオブジェクトと当たり判定を取る
	std::list<GameObject*> gameObjList;
	Game::System<SceneSystem>().GetActiveScene()->GetAllGameObjects(&gameObjList);
	std::vector<EntityId> containsEntityIds;
	for (auto obj : gameObjList)
	{
		// トランスフォーム取得
		EntityId id			  = obj->GetEntityId();
		Transform* pTransform = nullptr;
		Game::System<TransformCP>().TryGet(pTransform, id);
		if (pTransform == nullptr)
			continue;

		// ゲームオブジェクト自体の座標と判定をとる
		ContainmentType containmentType = frustum.Contains(pTransform->position);
		if (containmentType == ContainmentType::CONTAINS)
		{
			containsEntityIds.push_back(id);
		}
	}

	// ゲームオブジェクト選択イベントを呼び出す
	mtgb::GameObjectSelectedEvent event { .entityIds = containsEntityIds, .selectionMode = selectionMode_ };
	Game::System<EventManager>().GetEvent<mtgb::GameObjectSelectedEvent>().Invoke(event);
}

void mtgb::ImGuiEditorCamera::SurfaceSnap()
{
	// 選択オブジェクトの数が一つでないなら、return
	auto selectedEntityIds = Game::System<ImGuiEditor>().GetSelectedEntityId();
	if (selectedEntityIds.size() != 1)
	{
		return;
	}

	// プロジェクション行列、ビュー行列を取得
	Matrix4x4 proj, view;
	Game::System<CameraSystem>().GetProjMatrix(&proj);
	Game::System<CameraSystem>().GetViewMatrix(&view);

	// クリックした位置からレイを作成
	Vector2 sceneViewPos = Game::System<ImGuiRenderer>().GetSceneViewPos();
	Vector3 origin, end;
	ImGuiUtil::GetMouseRay(
		origin,
		end,
		proj,
		view,
		Game::System<ImGuiRenderer>().GetViewport(),
		{ sceneViewPos.x, sceneViewPos.y }
	);

	Vector3 direction = (end - origin).Normalize();

	const CameraSystem& camera = Game::System<CameraSystem>();
	// レイの距離
	float distance = camera.GetFar() - camera.GetNear();

	// 選択オブジェクトを除いた全オブジェクトに対してレイキャスト
	EntityId selectedEntityId = selectedEntityIds[0];
	Intersection::RaycastInfo info;
	EntityId entityId =
		Game::System<ColliderCP>()
			.RayCastHitAll(origin, direction, distance, &info, ColliderTag::GAME_OBJECT, selectedEntityId);
	if (entityId != INVALID_ENTITY)
	{
		// スナップしていく

		// 選択オブジェクトのTransform、Collider
		Transform& selectedTransform = Game::System<TransformCP>().Get(selectedEntityId);
		Collider& selectedCollider	 = Game::System<ColliderCP>().Get(selectedEntityId);

		float pushDistance = 0.0f;
		// レイに触れたオブジェクトの法線
		Vector3 n = info.normal;

		ColliderType type = selectedCollider.colliderType_;

		// 選択オブジェクトのコライダーの種類に応じて、押し出し距離を計算

		// 球の場合
		if (type == ColliderType::TYPE_SPHERE)
		{
			float radius = selectedCollider.GetRadius();
			pushDistance = std::abs(n.x) * radius + std::abs(n.y) * radius + std::abs(n.z) * radius;
		}
		// AABB、OBBの場合
		else if (type == ColliderType::TYPE_AABB || type == ColliderType::TYPE_OBB)
		{
			Vector3 extents = selectedCollider.GetExtents();
			// OBBならば、extentsを回転させる
			if (type == ColliderType::TYPE_OBB)
			{
				Matrix4x4 rotMat;
				selectedTransform.GenerateWorldRotationMatrix(&rotMat);
				extents = extents * rotMat;
			}
			pushDistance = std::abs(n.x) * extents.x + std::abs(n.y) * extents.y + std::abs(n.z) * extents.z;
		}
		// 接触したコライダーの面の法線方向に、コライダーのサイズ分押し出す
		selectedTransform.position = info.point + info.normal * pushDistance;
		selectedTransform.Compute();
	}
}

const char* ShowState(mtgb::CameraOperation _cameraOperation)
{
	using mtgb::CameraOperation;

	switch (_cameraOperation)
	{
		case CameraOperation::TRACK :
			return "Track";
		case CameraOperation::DOLLY :
			return "Dolly";
		case CameraOperation::PAN :
			return "Pan";
		case CameraOperation::ORBIT :
			return "Orbit";
		default :
			return "Unknown";
	}
}