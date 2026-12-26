/********************************************************************************/
/* Copyright (C) 2021 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "Core/Callbacks/CallbackList.h"
#include "Core/Callbacks/CallbackMacro.h"
#include "Core/Math/Rect.h"
#include "Core/Math/Vectors.h"

#include "Widgets/Events/PostedEventCallback.h"
#include "Widgets/Tools/Color.h"
#include "Widgets/Tools/Size.h"
#include "Widgets/Tools/SizeStyle.h"

struct Message;

namespace Core
{
	class Mat44f;
}

/********************************************************************/
/* Base class for Widget											*/		
/* Every widget local frame of reference is its top left corner.	*/
/* X goes right, Y goes down.										*/	
/* Every position is relative to the parent widget.					*/
/* Z is the depth of the widget, the closer to 0, the more on top	*/
/* the widget is.													*/	
/*																	*/
/* Screen coordinate :  origin : center of the screen				*/ 
/*						range : [-1, 1]								*/
/*																	*/		
/* UI coordinate :	origin : top left of the screen					*/
/*					range : [0, window size]						*/
/*																	*/
/* All the widgets dimensions are in pixels and independent of the	*/
/* main window size and resolution									*/
/* The positions are in UI coordinate.								*/
/********************************************************************/
namespace Widgets
{
	class BaseEvent;
	class GlobalEvent;
	class FocusEvent;
	class MouseEvent;

	class Widget
	{
		friend class WidgetMgr;

	public:

		//All the widgets (including the text) are between the near and far plane. The distances are in world space.
		static const float NEAR_CAMERA_PLANE;
		static const float FAR_CAMERA_PLANE;

		enum class HPOSITION_STYLE
		{
			LEFT,
			CENTER,
			RIGHT,
			NONE		//Use the provided position
		};

		enum class VPOSITION_STYLE
		{
			TOP,
			MIDDLE,
			BOTTOM,
			NONE		//Use the provided position
		};

		enum class FOCUS_POLICY
		{
			DEFAULT,
			NO_FOCUS
		};

		Widget();
		Widget(uint32_t w, uint32_t h, int32_t x, int32_t y);
		virtual ~Widget();

		virtual void Update(uint64_t dt); //Real time update called every frame.

		// Draw the widgets using the gfx api.
		// windowSize : size of the entire window
		// scissor : rectangle from which the widgets must be cropped.
		virtual void Draw(const Core::Float2& windowSize, const Core::Rect& scissor);

		virtual void Resize(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize);

		virtual bool Handle(const GlobalEvent& event); //Handle events and propagate to children

		virtual void AddWidget(Widget* pWidget);
		virtual void InsertWidget(Widget* pWidget, int position);
		virtual void DeleteChild(Widget* pWidget);
		virtual void DeleteAllChildren();

		virtual void Enable(bool recursive = true);
		virtual void Disable(bool recursive = true);

		// Set local x coordinate from the top left corner of the parent widget
		void SetX(int32_t x);

		// Set local y coordinate from the top left corner of the parent widget
		void SetY(int32_t y);

		void SetSize(const Core::UInt2& size);
		void SetWidth(uint32_t width);
		void SetHeight(uint32_t height);

		void SetFocus();

		void SetBackgroundColor(const Color& color);
		void SetSizePolicy(SizePolicy width, SizePolicy height);
		void SetSizePolicy(SizePolicy policy);	// Apply the same policy for width and height
		void SetPositionStyle(HPOSITION_STYLE hStyle, VPOSITION_STYLE vStyle);

		void SetName(const std::string& name);

		void SetFocusPolicy(FOCUS_POLICY policy, bool recursive = false);

		int32_t GetX() const; //Get the local x coordinate from the top left corner
		int32_t GetY() const; //Get the local y coordinate from the top left corner

		Core::Int2 GetPosition() const;
		Core::UInt2 GetSize() const;
		Core::UInt2 GetDesiredSize() const;

		SizePolicy GetWidthSizePolicy() const;
		SizePolicy GetHeightSizePolicy() const;

		int32_t GetScreenX() const; //Get the x coordinate from the top left corner
		int32_t GetScreenY() const; //Get the y coordinate from the top left corner

		uint32_t GetWidth() const;
		uint32_t GetHeight() const;

		FOCUS_POLICY GetFocusPolicy() const;
		bool HasFocus() const;

		const std::vector<Widget*>& GetChildren() const;
		uint32_t GetChildrenCount() const;

		Widget* GetChild(int ii);

		Widget* GetParent();

		bool IsInsideVisibleRect(uint32_t screenX, uint32_t screenY) const;
		bool IsEnabled() const;

		void CaptureMouse();	//Receive the mouse events events if the mouse is not on the widget
		void ReleaseMouse();	//Stop receiving the mouse events

		// Measure the desired size of the widget. The return size must be finite.
		Size Measure(const Size& availableSize);

		// Calculate the final rectangle of the widget
		void Arrange(const Core::UInt2& availableSize, const Core::Int3& parentPosition);

		// Customized measurement of content. availableSize is the available size of the widget to display its children.
		// The returned Size must not be infinite.
		virtual Size MeasureContent(const Size& availableSize);

		virtual void ArrangeContent(const Core::UInt2& parentSize, const Core::Int3& parentPosition);

		virtual void ReComputeSize(const Core::UInt2& parentSize);
		virtual void ReComputeSize_PostChildren(); //recompute the size after the resize children for the FIT style.
		virtual void ReComputePosition(const Core::Int3& parentAbsPos, const Core::UInt2& parentSize);
		virtual void ResizeChildren();

		void PostEvent(const PostedEventCallback& event);

		/* Let's put all events declaration here*/
		EVENT_DECL(MouseEnter, void(const MouseEvent&))
		EVENT_DECL(MouseExit, void(const MouseEvent&))
		EVENT_DECL(MouseMove, void(const MouseEvent&))
		EVENT_DECL(MouseDown, void(const MouseEvent&))
		EVENT_DECL(MouseUp, void(const MouseEvent&))
		EVENT_DECL(MouseDoubleClick, void(const MouseEvent&))
		EVENT_DECL(FocusGained, void(const FocusEvent&))
		EVENT_DECL(FocusLost, void(const FocusEvent&))

	protected:

		class LayoutData
		{
		public:
			SizePolicy m_widthPolicy;
			SizePolicy m_heightPolicy;
			HPOSITION_STYLE m_hPositionStyle;
			VPOSITION_STYLE m_vPositionStyle;
			Core::UInt2 m_defaultSize; // size provided by the client and used when style is default
		};

		Core::UInt2 m_size; //current size in pixels
		Core::UInt2 m_desiredSize; //desired size calculated during the Measure step.
		Core::Int3 m_locPos; //local position of the top left corner in pixel
		Core::Int3 m_absPos; //absolute position (from the top left corner)

		char m_padding[8];
		Color m_backgroundColor;
		Color m_borderColor;
		bool m_showBorder;
		int m_borderWidth;

		bool m_hover;	//Indicate if the mouse is hovering the widget;
		bool m_enabled;	//If a widget is disabled, it is not rendered and doesn't receive messages

		std::vector<Widget*> m_children;
		Widget* m_pParent;

		//Layout information used to compute the size and position of the widget.
		//All the members of LayoutDat should be read only for the Widget class. Only the user cshould change values.
		LayoutData m_layout;

		FOCUS_POLICY m_focusPolicy;

		std::string m_name;

		Core::Rect m_visibleRect;
		bool m_isVisibleRectDirty;

		void ComputeWVPMatrix(const Core::Float2& windowSize, Core::Mat44f& wvp) const;

	protected:
		virtual void Internal_Render(); //only used by widgets rendering 3d like a viewport

	};

}

