#pragma once


#include "MeshTypes.h"

namespace GomiEngine::Graphics
{
    class MeshBuilder
    {
    public:
        // cube
        static MeshPC CreateVertexCubePC(float size, const Color& color);
        static MeshPC CreateCubePC(float size);
        static MeshPX CreateCubePX(float size);

        // rectangle/box
        static MeshPC CreateBoxPC(float width, float height, float depth);

        // pyramid
        static MeshPC CreatePyramidPC(float size);

        // plane
        static MeshPC CreatePlanePC(int numRows, int numColumns, float spacing, bool horizontal = true);
        static MeshPX CreatePlanePX(int numRows, int numColumns, float spacing, bool horizontal = true);
        static Mesh CreatePlane(int numRows, int numColumns, float spacing, bool horizontal = true);

        // cylinder
        static MeshPC CreateCylinderPC(int slices, int rings);
        static MeshPC CreateCylinderPC2(int slices, int rings);

        // sphere
        static MeshPC CreateSpherePC(int slices, int rings, int radius);
        static MeshPX CreateSpherePX(int slices, int rings, int radius);
        static Mesh CreateSphere(int slices, int rings, int radius);

        // sky sphere
        static MeshPX CreateSkySpherePX(int slices, int rings, int radius);

        // screen quad
        static MeshPX CreateScreenQuadPX();

        // sprite quad
        static MeshPX CreateSpriteQuad(float width, float height);
    };
}
