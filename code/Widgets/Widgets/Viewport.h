/********************************************************************************/
/* Copyright (C) 2023 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include "Widgets/Widget.h"

namespace Core
{
	class Mat44f;
	class Vec4f;
}

namespace Rendering
{
	class RenderTarget;
}

namespace Widgets
{
	class Viewport : public Widget
	{
	public:
		Viewport(int width, int height, bool updateAlwaysEnabled = false);
		~Viewport();

		void ClearDepthBuffer();

		void Update(uint64_t dt) override;

		void Draw(const Core::Float2& windowSize, const Core::Rect& scissor) override;

		Core::Vec4f Compute3dPosition(const Core::UInt2& windowAbsPos, const Core::Mat44f& view, const Core::Mat44f& proj) const;

		void BeginScene(bool clear = true);
		void EndScene();

		Rendering::RenderTarget* GetRenderTarget();

		EVENT_DECL(Update, void(uint64_t)) //Real time update called every frame
		EVENT_DECL(Render, void()) //Do all your rendering inside this event
		EVENT_DECL(PreRender, void()) //Called before rendering in the final render target

	protected:
		int m_width;
		int m_height;

		float m_aspectRatio;

		Rendering::RenderTarget* m_pRenderTarget; //the render target where this viewport will do the rendering

	private:

		bool m_updateEnabled; //true if the update event should be called

		void Internal_Render() override;
	};
}