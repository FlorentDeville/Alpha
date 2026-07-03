/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

namespace Core
{
	class Float4;
	class Mat44f;
}

namespace Rendering
{
	class Mesh;
	class PipelineState;
	class RootSignature;
}

namespace Systems
{
	namespace DebugRenderer
	{
		void Init();
		void Shutdown();

		Rendering::Mesh* GetCubeMesh();
		Rendering::Mesh* GetConeMesh();
		Rendering::Mesh* GetCylinderMesh();
		Rendering::Mesh* GetSphereMesh();
		Rendering::Mesh* GetTorusMesh();

		void RenderPrimitiveCylinder(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe);
		void RenderPrimitiveCone(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe);
		void RenderPrimitiveTorus(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe);
		void RenderPrimitiveCube(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe);
		void RenderPrimitiveSphere(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe);

		void RenderDebugShape(const Rendering::Mesh* pMesh, const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe);

	};
}
