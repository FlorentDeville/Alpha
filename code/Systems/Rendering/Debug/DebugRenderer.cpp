/********************************************************************************/
/* Copyright (C) 2026 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#include "Systems/Rendering/Debug/DebugRenderer.h"

#include "Core/Math/Mat44f.h"
#include "Core/Math/Vectors.h"

#include "Rendering/BaseShape.h"
#include "Rendering/Mesh/Mesh.h"
#include "Rendering/PipelineState/PipelineStateDesc.h"
#include "Rendering/PipelineState/PipelineState.h"
#include "Rendering/RenderModule.h"
#include "Rendering/RootSignature/RootSignatureMgr.h"
#include "Rendering/Shaders/ShaderMgr.h"

#include "Systems/Rendering/RenderSettings.h"

namespace Systems
{
	namespace DebugRenderer
	{
		Rendering::PipelineState* g_pBaseShapePso;
		Rendering::RootSignature* g_pBaseShapeRootSig;

		Rendering::PipelineState* g_pDebugWireframePso;
		Rendering::RootSignature* g_pDebugWireframeRootSig;

		Rendering::Mesh* g_pCylinderMesh;
		Rendering::Mesh* g_pConeMesh;
		Rendering::Mesh* g_pTorusMesh;
		Rendering::Mesh* g_pCubeMesh;
		Rendering::Mesh* g_pSphereMesh;

		void Init()
		{
			Rendering::RootSignatureMgr& rootSigMgr = Rendering::RootSignatureMgr::Get();
			Rendering::ShaderMgr& shaderMgr = Rendering::ShaderMgr::Get();

			//basic shape material (should be an app resources?)
			{
				g_pBaseShapeRootSig = rootSigMgr.GetRootSignature(Rendering::EngineRootSigs::BASE_SHAPE);

				Rendering::Shader* pBaseShapeVS = shaderMgr.GetShader(Rendering::EngineShaders::BASE_SHAPE_VS);
				Rendering::Shader* pBaseShapePS = shaderMgr.GetShader(Rendering::EngineShaders::BASE_SHAPE_PS);

				Rendering::PipelineStateDesc psoDesc;
				psoDesc.m_pRs = g_pBaseShapeRootSig;
				psoDesc.m_pVs = pBaseShapeVS;
				psoDesc.m_pPs = pBaseShapePS;

				psoDesc.m_sampleDesc.m_count = RenderSettings::s_msaaSampleCount;
				psoDesc.m_sampleDesc.m_quality = RenderSettings::s_msaaQualityLevel;

				g_pBaseShapePso = new Rendering::PipelineState();
				g_pBaseShapePso->Init_Generic(psoDesc);
			}

			//debug wireframe material
			{
				g_pDebugWireframeRootSig = rootSigMgr.GetRootSignature(Rendering::EngineRootSigs::DEBUG_WIREFRAME);

				Rendering::PipelineStateDesc psoDesc;
				psoDesc.m_pRs = g_pDebugWireframeRootSig;
				psoDesc.m_pVs = shaderMgr.GetShader(Rendering::EngineShaders::DEBUG_WIREFRAME_VS);
				psoDesc.m_pPs = shaderMgr.GetShader(Rendering::EngineShaders::DEBUG_WIREFRAME_PS);
				psoDesc.m_fillMode = Rendering::FillMode::WIREFRAME;

				psoDesc.m_sampleDesc.m_count = RenderSettings::s_msaaSampleCount;
				psoDesc.m_sampleDesc.m_quality = RenderSettings::s_msaaQualityLevel;

				g_pDebugWireframePso = new Rendering::PipelineState();
				g_pDebugWireframePso->Init_Generic(psoDesc);
			}

			//create primitive mesh
			{
				g_pCylinderMesh = new Rendering::Mesh();
				Rendering::BaseShape::CreateCylinder(g_pCylinderMesh, 1, 1, 40);

				g_pConeMesh = new Rendering::Mesh();
				Rendering::BaseShape::CreateCone(g_pConeMesh, 1, 1, 40);

				g_pTorusMesh = new Rendering::Mesh();
				Rendering::BaseShape::CreateTorus(g_pTorusMesh, 2, 0.02f, 40);

				g_pCubeMesh = new Rendering::Mesh();
				Rendering::BaseShape::CreateCube(g_pCubeMesh);

				g_pSphereMesh = new Rendering::Mesh();
				Rendering::BaseShape::CreateSphere(g_pSphereMesh, 10, 10);
			}
		}

		void Shutdown()
		{
			delete g_pBaseShapePso;
			g_pBaseShapePso = nullptr;

			delete g_pDebugWireframePso;
			g_pDebugWireframePso = nullptr;

			delete g_pCylinderMesh;
			delete g_pConeMesh;
			delete g_pTorusMesh;
			delete g_pCubeMesh;
			delete g_pSphereMesh;
		}

		Rendering::Mesh* GetCubeMesh()
		{
			return g_pCubeMesh;
		}

		Rendering::Mesh* GetConeMesh()
		{
			return g_pConeMesh;
		}

		Rendering::Mesh* GetCylinderMesh()
		{
			return g_pCylinderMesh;
		}

		Rendering::Mesh* GetSphereMesh()
		{
			return g_pSphereMesh;
		}

		Rendering::Mesh* GetTorusMesh()
		{
			return g_pTorusMesh;
		}

		void RenderPrimitiveCylinder(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe)
		{
			RenderDebugShape(g_pCylinderMesh, wvp, color, wireframe);
		}

		void RenderPrimitiveCone(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe)
		{
			RenderDebugShape(g_pConeMesh, wvp, color, wireframe);
		}

		void RenderPrimitiveTorus(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe)
		{
			RenderDebugShape(g_pTorusMesh, wvp, color, wireframe);
		}

		void RenderPrimitiveCube(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe)
		{
			RenderDebugShape(g_pCubeMesh, wvp, color, wireframe);
		}

		void RenderPrimitiveSphere(const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe)
		{
			RenderDebugShape(g_pSphereMesh, wvp, color, wireframe);
		}

		void RenderDebugShape(const Rendering::Mesh* pMesh, const Core::Mat44f& wvp, const Core::Float4& color, bool wireframe)
		{
			Rendering::RenderModule& renderer = Rendering::RenderModule::Get();

			if (wireframe)
			{
				renderer.BindMaterial(*g_pDebugWireframePso, *g_pDebugWireframeRootSig);

				struct DebugObjectParam
				{
					Core::Mat44f g_wvp;
					Core::Float4 g_color;
				};

				DebugObjectParam param;
				param.g_wvp = wvp;
				param.g_color = color;

				renderer.SetConstantBuffer(0, sizeof(DebugObjectParam), &param, 0);
			}
			else
			{
				renderer.BindMaterial(*g_pBaseShapePso, *g_pBaseShapeRootSig);
				renderer.SetConstantBuffer(0, sizeof(Core::Mat44f), &wvp, 0);
				renderer.SetConstantBuffer(0, sizeof(DirectX::XMFLOAT4), &color, sizeof(Core::Mat44f) / 4);
			}

			renderer.RenderDebugMesh(pMesh);
		}
	}
}
