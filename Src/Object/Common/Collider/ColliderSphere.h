#pragma once
#include <DxLib.h>
#include "ColliderBase.h"

class ColliderModel;

class ColliderSphere : public ColliderBase
{
public:

    // 球体コライダーデータ
    struct Data
    {
        VECTOR localPos = { 0.0f, 0.0f, 0.0f };
        float radius = 0.0f;
    };

    // コンストラクタ
    ColliderSphere(
        TAG tag,
        const std::vector<TAG>& targetTags,
        const Transform* follow,
        const VECTOR& localPos,
        float radius,
        int patrTag = 0);

    // コンストラクタ
    ColliderSphere(
        TAG tag,
        const std::vector<TAG>& targetTags,
        const Transform* follow,
        const Data& data,
        int patrTag = 0);

    // デストラクタ
    ~ColliderSphere(void) override = default;

    // データ構造体の設定・取得
    void SetData(const Data& data) { data_ = data; }
    const Data& GetData(void) const { return data_; }

    // 親Transformからの相対位置を取得
    const VECTOR& GetLocalPos(void) const { return data_.localPos; }

    // 親Transformからの相対位置をセット
    void SetLocalPos(const VECTOR& localPos) { data_.localPos = localPos; }

    // ワールド座標を取得
    VECTOR GetPos(void) const { return GetRotPos(data_.localPos); }

    // 半径
    float GetRadius(void) const { return data_.radius; }

    void SetRadius(float radius) { data_.radius = radius; }

protected:

    // デバッグ用描画
    void DrawDebug(int color) override;

private:

    // デバッグ表示の球体ポリゴン分割数
    static constexpr int DIV_NUM = 6;

    // 球体データ
    Data data_;

};