#include "Game.h"
#include "SceneFactory.h"
#include "PostEffectManager.h"
#include "GaussianBlur.h"
#include "Outline.h"
#include "Bloom.h"
#include "RadialBlur.h"
#include "Dissolve.h"
#include "Random.h"
#include "Darken.h"
#include "Grayscale.h"
#include "Vignette.h"
#include "HSVAdjust.h"
#include "application/command/input/InputMapping.h"

void Game::Initialize()
{
	Dict::Framework::Initialize();
	InputMapping::GetInstance()->Initialize();

	// 使えるエフェクトの種類を登録
	postEffectManager_->RegisterFactory("GaussianBlur",
		[]{ return std::make_unique<GaussianBlur>(); });
	postEffectManager_->RegisterFactory("Outline",
		[]{ return std::make_unique<Outline>(); });
	postEffectManager_->RegisterFactory("Bloom",
		[]{ return std::make_unique<Bloom>(); });
	postEffectManager_->RegisterFactory("RadialBlur",
		[]{ return std::make_unique<RadialBlur>(); });
	postEffectManager_->RegisterFactory("Dissolve",
		[]{ return std::make_unique<Dict::Dissolve>(); });
	postEffectManager_->RegisterFactory("Random",
		[]{ return std::make_unique<Random>(); });
	postEffectManager_->RegisterFactory("Darken",
		[]{ return std::make_unique<Dict::Darken>(); });
	postEffectManager_->RegisterFactory("Grayscale",
		[]{ return std::make_unique<Grayscale>(); });
	postEffectManager_->RegisterFactory("Vignette",
		[]{ return std::make_unique<Vignette>(); });
	postEffectManager_->RegisterFactory("HSVAdjust",
		[]{ return std::make_unique<HSVAdjust>(); });

	// シーンマネージャーに最初のシーンをセット
	sceneManager_->Initialize("TITLE");

	

	/*sceneManager_->ChangeScene("GAMEPLAY");*/

	// クラッシュ用
	/*uint32_t* p = nullptr;
	*p = 100;*/
}

void Game::Finalize()
{
	sceneManager_->Finalize();

	InputMapping::Finalize();

	Dict::Framework::Finalize();
}

void Game::Update()
{
	// 規定クラスの更新処理
	Dict::Framework::Update();

	imguiManager_->Begin();

	deltaTimeManager_->ImGuiDebug();

	sceneManager_->Update(deltaTime_);

	imguiManager_->End();
}

void Game::Draw()
{
	dissolveManager_->BeginFrame();

	// World Canvasへ既存のシーン描画をまとめる。
	canvasManager_->BeginDraw(Dict::BuiltinCanvas::kWorld);
	srvManager_->PreDraw();
	sceneManager_->Draw(Dict::BuiltinCanvas::kWorld);
	canvasManager_->EndDraw();

	// PostEffectの影響を受けないUIを別Canvasへ描画する。
	canvasManager_->BeginDraw(Dict::BuiltinCanvas::kUI);
	srvManager_->PreDraw();
	sceneManager_->Draw(Dict::BuiltinCanvas::kUI);
	canvasManager_->EndDraw();

	canvasManager_->ApplyPostEffects();
	canvasManager_->CompositeToBackBuffer();

	imguiManager_->Draw();

	dxBase_->PostDraw();
}

