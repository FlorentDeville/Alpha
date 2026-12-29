/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include <deque>
#include <set>
#include <vector>

#include "Core/Singleton.h"

#include "OsWin/Cursor/Cursor.h"

#include "Rendering/Font/Font.h"
#include "Rendering/Mesh/MeshId.h"
#include "Rendering/PipelineState/PipelineState.h"
#include "Rendering/PipelineState/PipelineStateId.h"
#include "Rendering/RenderModule.h"

#include "Resources/AppResourceId.h"

#include "Widgets/Events/EventType.h"
#include "Widgets/Events/GlobalEvent.h"
#include "Widgets/Events/KeyboardEvent.h"
#include "Widgets/Events/MouseEvent.h"
#include "Widgets/Events/MouseWheelEvent.h"
#include "Widgets/Events/PostedEventCallback.h"
#include "Widgets/IconId.h"

struct Message;

namespace Os
{
	class SysWindow;
	class UIMessage;
}

namespace Widgets
{
	class Button;
	class GlobalEvent;
	class Icon;
	class Container;
	class Layout;
	class Shortcut;
	class SliderFloat;
	class Split;
	class TextBox;
	class Viewport;
	class Viewport_v2;
	class Widget;

	class WidgetMgrParameter
	{
	public:
		std::string m_gameShaderPath;
		Os::SysWindow* m_pMainWindow;
	};

	//Manager for all the widgets.
	//The order of execution in each frame is HandleMsg, Update and finally Render.
	//HandleMsg converts inputs to widgets callbacks (onclick, onmove, etc).
	class WidgetMgr : public Core::Singleton<WidgetMgr>
	{
		friend class Widgets::Button;
		friend class Widgets::Container;
		friend class Widgets::Icon;
		friend class Widgets::Layout;
		friend class Widgets::SliderFloat;
		friend class Widgets::Split;
		friend class Widgets::TextBox;
		friend class Widgets::Viewport;
		friend class Widgets::Viewport_v2;
		friend class Widgets::Widget;

	public:
		WidgetMgr();
		~WidgetMgr();

		void Init(const WidgetMgrParameter& parameter);

		void Release();

		void RegisterWidget(Widget* pWidget);	
		void UnregisterWidget(Widget* pWidget);

		void RegisterShortcut(Shortcut* pShortcut);
		void UnregisterShortcut(Shortcut* pShortcut);

		void SetRoot(Widget* pRoot);

		void Update(uint64_t dt);

		void Render();

		void Draw();

		void Resize();

		//Handle messages coming from windows
		void HandleMsg(const Os::UIMessage& msg);

		Rendering::FontId GetUIFontId() const;

		//Return the position of the cursor in the entire screen.
		DirectX::XMINT2 GetCursorPosition() const;

		void SetFocus(Widget* pWidget);
		void CaptureMouse(Widget* pWidget);

		void RequestResize();
		void RequestWidgetDeletion(Widget* pWidget);
		void RequestWidgetUnregistration(Widget* pWidget);

		void OpenModalWindow(Widget* pModalWindow);
		void CloseModalWindow();

		void OpenOverlay(Widget* pOverlay);
		void CloseOverlay();

		Rendering::TextureId GetIconTextureId(IconId iconId) const;

		Rendering::PipelineStateId GetBaseWidgetPsoId() const;
		Rendering::PipelineStateId GetIconWidgetPsoId() const;
		Rendering::MeshId GetQuadMeshId() const;

		void SetCursorId(Os::CursorId id);
		void ResetCursorId();

		void PostEvent(const PostedEventCallback& callback);

	private:

		std::set<Widget*> m_widgets;
		std::deque<Widget*> m_sortedWidgets; //sorted from the deepest to the highest.
		std::deque<Widget*> m_sortedWidgetsModal; //sorted from the deepest to the highest.

		Widget* m_pFocusedWidget;	//Widget currently getting the focus. It will receive the keyboard event
		Widget* m_pCapturedWidget;	//Widget current requesting to capture the mouse event.

		Widget* m_pRoot;			//Main window
		Widget* m_pOverlay;			//Overlay always displayed on top of the main window. It can be a menu or a modal window

		bool m_isOverlayModal;		//True when the overlay is a modal window. A modal window can't be closed when cloicked outside.

		int32_t m_prevMouseX;
		int32_t m_prevMouseY;

		//Ids of resources used to render widgets
		Rendering::PipelineStateId m_baseWidgetPsoId;
		Rendering::PipelineStateId m_iconWidgetPsoId;
		Rendering::MeshId m_quadMeshId;

		Rendering::PipelineStateId m_widgetViewportPsoId;	//this could be turned into a material
		Rendering::FontId m_segoeUIFontId;

		Rendering::TextureId m_iconTextureIdArray[static_cast<int>(IconId::kCount)];

		//Rendering::PipelineStateId m_objectIdsPsoId; //pso used to render the object ids frame buffer. This should not be here, it's specific to the level editor

		bool m_resizeRequest;
		std::vector<Widget*> m_deleteRequestArray;
		std::vector<Widget*> m_unregisterRequestArray;

		Os::SysWindow* m_pMainSysWindow;

		Os::CursorId m_cursorId;

		std::vector<Shortcut*> m_shortcutsArray;

		Core::Array<PostedEventCallback> m_postedEvents;

		void ComputeSortedWidgetQueue();

		const Widget* GetFocusedWidget() const;

		void ConvertMessageToEvent(const Widget* pWidget, const Os::UIMessage& msg, GlobalEvent& event) const;

		Rendering::TextureId LoadApplicationResourceImage(AppResources::AppResourceId id) const;

		void HandleMsg(const Os::UIMessage& msg, std::deque<Widget*>* widgetsSortedQueue);
	};
}
