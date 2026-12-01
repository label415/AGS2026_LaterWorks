#pragma once
#include <DxLib.h>
#include <memory>
#include <vector>

class ColliderSphere;
class ColliderCapsule;
class ColliderLine;
class ColliderModel;

class CollisionUtility
{
public:

    // デフォルトの押し出し判定パラメータ
    static constexpr float DEFAULT_PUSH_DISTANCE = 0.5f;
    static constexpr int DEFAULT_MAX_TRY_CNT = 5;
    static constexpr int DEFAULT_CAMERA_MAX_TRY_CNT = 10;
    static constexpr float DEFAULT_CAMERA_PUSH_DISTANCE = 2.0f;

    // カプセル同士の当たり判定を行う
    static bool IsHit(
        const ColliderCapsule& capsule1,
        const ColliderCapsule& capsule2);

    // カプセルと球体の当たり判定を行う
    static bool IsHit(
        const ColliderCapsule& capsule,
        const ColliderSphere& sphere);

    // カプセルとモデルの当たり判定を行う
    static bool IsHit(
        const ColliderCapsule& capsule,
        const ColliderModel& model,
        bool isExclude = false,
        bool isTarget = false);

    // 球体とモデルの当たり判定を行う
    static bool IsHit(
        const ColliderSphere& sphere,
        const ColliderModel& model,
        bool isExclude = false,
        bool isTarget = false);

    // ラインとモデルの当たり判定を行う
    static bool IsHit(
        const ColliderLine& line,
        const ColliderModel& model,
        bool isExclude = false,
        bool isTarget = false);

    // モデルのフレーム内のポリゴンが有効かどうかを判定する
    static bool IsValidPoly(
        const ColliderModel& model,
        int frameIdx,
        bool isExclude,
        bool isTarget);

    // 押し出し量計算処理
    // カプセル同士の押し出しベクトルを計算する
    static VECTOR CalcPushCapsuleCapsule(
        const ColliderCapsule& a,
        const ColliderCapsule& b, 
        float distance = DEFAULT_PUSH_DISTANCE);

    // カプセルがモデルの複数ポリゴンから受ける総押し戻しベクトルを計算する
    static VECTOR CalcPushCapsuleModel(
        const ColliderCapsule& capsule,
        const ColliderModel& model,
        const VECTOR& pos,
        int maxTryCnt = DEFAULT_MAX_TRY_CNT,
        float pushDistance = DEFAULT_PUSH_DISTANCE,
        bool isExclude = false,
        bool isTarget = false);

    // 球体がモデルから受ける総押し戻しベクトルを計算する
    static VECTOR CalcPushSphereModel(
        const ColliderSphere& sphere,
        const ColliderModel& model,
        const VECTOR& pos,
        int maxTryCnt = DEFAULT_MAX_TRY_CNT,
        float pushDistance = DEFAULT_PUSH_DISTANCE,
        bool isExclude = false,
        bool isTarget = false);

    // ラインがモデルから受ける上方向への押し上げ量を計算する
    static VECTOR CalcPushUpLineModel(
        const ColliderLine& line,
        const ColliderModel& model,
        const float& currentPosY,
        float pushDistance = 0.0f,
        bool isExclude = false,
        bool isTarget = false);

    // カメラがモデルに衝突しない後ろに押し出すベクトルを計算する
    static VECTOR CalcCameraPushBack(
        const ColliderSphere& sphere,
        const ColliderModel& model,
        const VECTOR& startPos,
        const VECTOR& cameraPos,
        int maxTryCnt = DEFAULT_CAMERA_MAX_TRY_CNT,
        float pushDistance = DEFAULT_CAMERA_PUSH_DISTANCE,
        bool isExclude = false,
        bool isTarget = false);

private:

    // 三角ポリゴンの頂点インデックス
    static constexpr int TRIANGLE_VERTEX_0 = 0;
    static constexpr int TRIANGLE_VERTEX_1 = 1;
    static constexpr int TRIANGLE_VERTEX_2 = 2;

    // カプセルが三角ポリゴンから受ける法線方向への押し戻しベクトルを計算する
    static VECTOR CalcPushCapsuleTriangle(
        const ColliderCapsule& capsule,
        const MV1_COLL_RESULT_POLY& poly,
        const VECTOR& pos,
        int maxTryCnt = DEFAULT_MAX_TRY_CNT,
        float pushDistance = DEFAULT_PUSH_DISTANCE);

    // 球体が三角ポリゴンから受ける法線方向への押し戻しベクトルを計算する
    static VECTOR CalcPushSphereTriangle(
        const ColliderSphere& sphere,
        const MV1_COLL_RESULT_POLY& poly,
        const VECTOR& pos,
        int maxTryCnt = DEFAULT_MAX_TRY_CNT,
        float pushDistance = DEFAULT_PUSH_DISTANCE);

    // ラインがモデルのポリゴンと交差する最近接ポリゴンを取得する
    static bool TryGetNearestHitPolyLineModel(
        const ColliderModel& model,
        const VECTOR& startPos,
        const VECTOR& endPos,
        MV1_COLL_RESULT_POLY& outHitPoly,
        bool isExclude = false,
        bool isTarget = false);

    // 線分上の指定位置に最も近い点を取得する
    static VECTOR GetNearestPointOnSegment(const VECTOR& startPos,
        const VECTOR& endPos, const VECTOR& targetPos);

};