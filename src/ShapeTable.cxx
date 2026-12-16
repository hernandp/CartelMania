/*****************************************************************************

    CartelMania
	Copyright(C) 2017 Hernán Di Pietro

	This program is free software : you can redistribute it and / or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.If not, see < http://www.gnu.org/licenses/>.

*****************************************************************************/
#include "stdafx.h"
#include "ShapeTable.h"
#include "debug.h"
#include "Geometry.h"

using namespace std;

// Base function catalog
//
// (sin(2*PI*x)+1) / 2        Wave
// sin(PI*x)			      Arch
// (x)                        Linear
// (1-x)					  Inverted Linear
// 

void ShapeTable::Init()
{
	//
	// I18N Warning: Always keep English names stored HERE AS-IS, as they are
	//               referenced in saved XML files (see Banner::Serialize method). I18N must be done
	//               at 'UI level'.
	//

	dprintf(L"Initializing Shape Function Table...\n");

	m_table.push_back(std::make_pair(L"Rectangle", ShapeFunc(
		[](float x) { return 0.0f; }, 
		[](float x) { return 1.0f; })));

	m_table.push_back(std::make_pair(L"Right Pennant", ShapeFunc(
		[](float x) { return x; },
		[](float x) { return 1.0f -x; })));

	m_table.push_back(std::make_pair(L"Left Pennant", ShapeFunc(
		[](float x) { return 1.0f - x; },
		[](float x) { return x; })));

	m_table.push_back(std::make_pair(L"Right Flag", ShapeFunc(
		[](float x) { return 0.75f * x; },
		[](float x) { return 1.0f - 0.75f * x; })));

	m_table.push_back(std::make_pair(L"Left Flag", ShapeFunc(
		[](float x) { return 0.75f * (1.0f - x); },
		[](float x) { return 1.0f - 0.75f * (1.0f - x); })));

	m_table.push_back(std::make_pair(L"Slash Up", ShapeFunc(
		[](float x) { return -0.61f * x; },
		[](float x) { return -0.61f * x; })));

	m_table.push_back(std::make_pair(L"Slash Down", ShapeFunc(
		[](float x) { return 0.61f * x; },
		[](float x) { return 0.61f * x; })));

	m_table.push_back(std::make_pair(L"Taper Up", ShapeFunc(
		[](float x) { return 0.0f; },
		[](float x) {
			// Fit the DOS baseline while keeping the right end nearly level.
			const float t = 1.0f - x;
			return t*t*t*t * (1.0f - 1.2f*x + 2.0f*x*x);
		})));

	m_table.push_back(std::make_pair(L"Taper Down", ShapeFunc(
		[](float x) { return 0.0f; },
		[](float x) {
			// Mirror the Taper Up baseline so the drop is steepest at the right.
			const float t = 1.0f - x;
			return x*x*x*x * (1.0f - 1.2f*t + 2.0f*t*t);
		})));

	// The DOS left edge retains about 38.5% of full height, centered vertically.
	const auto taperLeftInset = [](float x) {
		const float t = 1.0f - x;
		const float curve = x*x*x*x * (1.0f - 1.2f*t + 2.0f*t*t);
		return 0.615f * (1.0f - curve);
	};
	m_table.push_back(std::make_pair(L"Taper Left", ShapeFunc(
		taperLeftInset,
		[taperLeftInset](float x) { return 1.0f - taperLeftInset(x); })));

	m_table.push_back(std::make_pair(L"Taper Right", ShapeFunc(
		[taperLeftInset](float x) { return taperLeftInset(1.0f - x); },
		[taperLeftInset](float x) { return 1.0f - taperLeftInset(1.0f - x); })));

	// Shared by arches and concave edges: zero at the middle, one at either end.
	const auto edgeCurve = [](float x) {
		const float z = 2.0f*x - 1.0f;
		const float u = z*z;
		return u * (0.75f + 0.25f*u);
	};
	const auto archDown = [edgeCurve](float x) { return 0.235f * (1.0f - edgeCurve(x)); };
	m_table.push_back(std::make_pair(L"Arch Down", ShapeFunc(archDown, archDown)));

	const auto archUp = [archDown](float x) { return -archDown(x); };
	m_table.push_back(std::make_pair(L"Arch Up", ShapeFunc(archUp, archUp)));

	// Fit the DOS wave in units of the 627-pixel reference letter height.
	const auto advancingWave = [](float x) {
		const float z = 1.0f - 2.0f*x;
		const float z2 = z*z;
		return z * (1.0f - z2) * (128.0f + 80.0f*z2*z2) / 627.0f;
	};
	m_table.push_back(std::make_pair(L"Advancing Wave", ShapeFunc(advancingWave, advancingWave)));

	const auto recedingWave = [advancingWave](float x) { return -advancingWave(x); };
	m_table.push_back(std::make_pair(L"Receding Wave", ShapeFunc(recedingWave, recedingWave)));

	// DOS Ribbon control points in y0, x1, y1, x2, y2, y3 order.
	m_table.push_back(std::make_pair(L"Ribbon", MakeBezierEnvelope(
		{ 6144, 80, 0, 176, 8192, 0 },
		{ 16384, 80, 8192, 176, 16384, 10240 })));

	const auto concaveEdge = [edgeCurve](float x) { return 0.6f * edgeCurve(x); };
	m_table.push_back(std::make_pair(L"Concave Up", ShapeFunc(
		[](float) { return 0.0f; }, concaveEdge)));

	m_table.push_back(std::make_pair(L"Concave Down", ShapeFunc(
		[concaveEdge](float x) { return -concaveEdge(x); },
		[](float) { return 0.0f; })));

	// Raise the cap line by 260 pixels at the center of a 461-pixel end height.
	m_table.push_back(std::make_pair(L"Convex Up", ShapeFunc(
		[](float x) {
			const float u = 4.0f*x*(1.0f - x);
			return -u * (296.0f - 36.0f*u) / 461.0f;
		},
		[](float) { return 0.0f; })));

	// The DOS baseline drops 270 pixels at the center from a 451-pixel end height.
	m_table.push_back(std::make_pair(L"Convex Down", ShapeFunc(
		[](float) { return 0.0f; },
		[](float x) {
			const float u = 4.0f*x*(1.0f - x);
			return u * (360.0f - u * (130.0f - 40.0f*u)) / 451.0f;
		})));

	const auto doubleConcaveEdge = [edgeCurve](float x) { return 0.625f * edgeCurve(x); };
	m_table.push_back(std::make_pair(L"Double Concave", ShapeFunc(
		[doubleConcaveEdge](float x) { return -doubleConcaveEdge(x); },
		doubleConcaveEdge)));

	// The DOS center extends 132 pixels above and below the 456-pixel end span.
	const auto doubleConvexEdge = [](float x) {
		const float u = 4.0f*x*(1.0f - x);
		return u * (158.0f - 26.0f*u) / 456.0f;
	};
	m_table.push_back(std::make_pair(L"Double Convex", ShapeFunc(
		[doubleConvexEdge](float x) { return -doubleConvexEdge(x); },
		doubleConvexEdge)));

	// The DOS tips meet at y=398 between the center edges at y=26 and y=757.
	const auto eyeInset = [](float x) {
		const float z = 2.0f*x - 1.0f;
		return z*z;
	};
	m_table.push_back(std::make_pair(L"Eye", ShapeFunc(
		[eyeInset](float x) { return (372.0f / 731.0f) * eyeInset(x); },
		[eyeInset](float x) { return (-359.0f / 731.0f) * eyeInset(x); })));

	m_table.push_back(std::make_pair(L"Over Paisley", MakeBezierEnvelope(
		{ 20165, 63, 0, 255, 0, 11974 },
		{ 20165, 82, 0, 255, 21741, 11974 })));

	m_table.push_back(std::make_pair(L"Under Paisley", MakeBezierEnvelope(
		{ 9767, 0, 0, 173, 21741, 1576 },
		{ 9767, 0, 21741, 192, 21741, 1576 })));

	// After normalization the DOS reflected edge has the opposite displacement.
	const auto teardrop = MakeBezierEdge({ 18425, 129, 18425, 255, 0, 18425 }, true);
	m_table.push_back(std::make_pair(L"Teardrop", ShapeFunc(
		teardrop, [teardrop](float x) { return -teardrop(x); })));

	m_table.push_back(std::make_pair(L"Kinky Ribbon", MakeBezierEnvelope(
		{ 6144, 176, 0, 80, 12288, 0 },
		{ 16384, 176, 4096, 80, 16384, 10240 })));
}
