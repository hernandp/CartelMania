#include "stdafx.h"
#include "Geometry.h"

using namespace Gdiplus;

static void Require(bool ok, const char* message)
{
	if (!ok)
		throw std::runtime_error(message);
}

static void CheckGrid(const ShapeFunc& shape, const std::function<float(float, float)>& expectedY,
	const char* error)
{
	// Offset, non-square source bounds expose normalization mistakes.
	std::vector<PointF> grid;
	for (int i = 0; i <= 100; ++i)
		for (int j = 0; j <= 4; ++j)
			grid.emplace_back(17.f + 2*i, 23.f + 20*j);

	GraphicsPath source;
	Require(source.AddLines(grid.data(), int(grid.size())) == Ok, "Grid creation failed");
	std::unique_ptr<GraphicsPath> result(ShapePath(source, shape, RectF()));
	PathData data;
	Require(result->GetPathData(&data) == Ok && data.Count == int(grid.size()), "Grid topology changed");
	RectF bounds;
	Require(result->GetBounds(&bounds) == Ok && bounds.Height > 0, "Empty shape");
	for (int k = 0; k < data.Count; ++k)
	{
		const float x = (k / 5) / 100.f;
		const float y = (k % 5) / 4.f;
		const PointF p = data.Points[k];
		// ShapePath returns local coordinates. ScaleToFit normalizes the output height.
		Require(fabsf(p.X / 200.f - x) < 1e-5f, "Horizontal displacement");
		const float actual = (p.Y - bounds.Y) / bounds.Height;
		Require(fabsf(actual - expectedY(x, y)) < 1e-5f, error);
	}
}

static void CheckTaper(const ShapeFunc& shape, float leftHeight, float rightHeight, const char* error)
{
	CheckGrid(shape, [=](float x, float y) {
		const float height = leftHeight*(1-x) + rightHeight*x;
		return 0.5f + (y - 0.5f) * height;
	}, error);
}

static void Render(const ShapeFunc& shape, const wchar_t* filename, int width = 816)
{
	FontFamily font(L"Impact");
	Require(font.GetLastStatus() == Ok, "Impact is required for the visual fixture");
	StringFormat format;
	format.SetFormatFlags(StringFormatFlagsNoWrap);
	GraphicsPath letters, source;
	Require(letters.AddString(L"Cartelmania", -1, &font, FontStyleRegular, 256, Point(0,0), &format) == Ok,
		"Cannot construct text");
	Require(letters.Flatten() == Ok, "Cannot flatten text");
	SubdividePath(letters, source);
	const RectF target(8, 8, REAL(width), 355);
	std::unique_ptr<GraphicsPath> path(ShapePath(source, shape, target));
	RectF bounds;
	Require(path->GetBounds(&bounds) == Ok && bounds.Width > 0 && bounds.Height > 0, "Empty text");
	Matrix fit;
	fit.Translate(target.X, target.Y);
	fit.Scale(target.Width / bounds.Width, target.Height / bounds.Height);
	fit.Translate(-bounds.X, -bounds.Y);
	Require(path->Transform(&fit) == Ok, "Cannot fit text");
	Bitmap bitmap(width + 16, 371);
	{
		Graphics graphics(&bitmap);
		graphics.Clear(Color::White);
		graphics.SetSmoothingMode(SmoothingModeAntiAlias);
		SolidBrush ink(Color::Black);
		Require(graphics.FillPath(&ink, path.get()) == Ok, "Cannot render text");
	}
	CLSID png;
	Require(SUCCEEDED(CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png))
		&& bitmap.Save(filename, &png) == Ok, "Cannot save PNG");
}

int wmain(int argc, wchar_t** argv)
{
	GdiplusStartupInput input;
	ULONG_PTR token;
	if (GdiplusStartup(&token, &input, nullptr) != Ok)
		return 1;
	int status = 0;
	try
	{
		ShapeTable table;
		// The document loader resolves the English Shape attribute by name.
		for (const auto name : { L"Rectangle", L"Right Pennant", L"Left Pennant",
			L"Right Flag", L"Left Flag", L"Slash Up", L"Slash Down", L"Taper Up",
			L"Taper Down", L"Taper Left", L"Taper Right", L"Arch Down", L"Arch Up",
			L"Advancing Wave", L"Receding Wave", L"Ribbon" })
			table.LookupName(name);
		const auto& right = table.LookupName(L"Right Pennant");
		const auto& left = table.LookupName(L"Left Pennant");
		const auto& rightFlag = table.LookupName(L"Right Flag");
		const auto& leftFlag = table.LookupName(L"Left Flag");
		CheckTaper(right, 1.f, 0.f, "Incorrect Right Pennant taper");
		CheckTaper(left, 0.f, 1.f, "Incorrect Left Pennant taper");
		CheckTaper(rightFlag, 1.f, 0.25f, "Incorrect Right Flag taper");
		CheckTaper(leftFlag, 0.25f, 1.f, "Incorrect Left Flag taper");
		const auto& slashUp = table.LookupName(L"Slash Up");
		CheckGrid(slashUp, [](float x, float y) {
			return (61.f * (1.f - x) + 100.f * y) / 161.f;
		}, "Incorrect Slash Up rise");
		const auto& slashDown = table.LookupName(L"Slash Down");
		CheckGrid(slashDown, [](float x, float y) {
			return (61.f * x + 100.f * y) / 161.f;
		}, "Incorrect Slash Down drop");
		const auto& taperUp = table.LookupName(L"Taper Up");
		CheckGrid(taperUp, [](float x, float y) {
			return 0.5f * y * (1.f + powf(1.f - x, 4.f) * (1.f - 1.2f*x + 2.f*x*x));
		}, "Incorrect Taper Up curve");
		// Baseline samples from straight stems in the DOS reference (pixel coordinates).
		for (const PointF& sample : { PointF(730, 508), PointF(780, 488), PointF(1109, 417),
			PointF(1162, 411), PointF(1319, 400), PointF(1570, 391), PointF(1740, 391) })
		{
			const float x = (sample.X - 397.f) / 1541.f;
			const float baseline = 391.f + 369.f * taperUp.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Taper Up differs from DOS baseline");
		}
		const auto& taperDown = table.LookupName(L"Taper Down");
		CheckGrid(taperDown, [](float x, float y) {
			return 0.5f * y * (1.f + powf(x, 4.f) * (1.8f - 2.8f*x + 2.f*x*x));
		}, "Incorrect Taper Down curve");
		for (const PointF& sample : { PointF(730, 394), PointF(1109, 409), PointF(1162, 414),
			PointF(1319, 435), PointF(1570, 497), PointF(1620, 517), PointF(1716, 567),
			PointF(1734, 576), PointF(1784, 611) })
		{
			const float x = (sample.X - 397.f) / 1541.f;
			const float baseline = 394.f + 369.f * taperDown.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Taper Down differs from DOS baseline");
		}
		const auto& taperLeft = table.LookupName(L"Taper Left");
		CheckGrid(taperLeft, [](float x, float y) {
			const float curve = powf(x, 4.f) * (1.8f - 2.8f*x + 2.f*x*x);
			return 0.5f + (y - 0.5f) * (0.385f + 0.615f * curve);
		}, "Incorrect Taper Left curve");
		// Full-height letters in the DOS reference, including the dot of the i.
		struct EdgeSample { float x, top, bottom; };
		const EdgeSample edges[] = {
			{604, 255, 533}, {1116, 246, 541}, {1162, 243, 544},
			{1633, 141, 644}, {1655, 129, 653}, {1675, 117, 664}
		};
		for (const auto& sample : edges)
		{
			const float x = (sample.x - 528.f) / 1275.f;
			const float top = 29.f + 364.f * taperLeft.topFunc(x);
			const float bottom = 393.f + 364.f * taperLeft.bottomFunc(x);
			Require(fabsf(top - sample.top) <= 5.f && fabsf(bottom - sample.bottom) <= 5.f,
				"Taper Left differs from DOS edges");
		}
		const auto& taperRight = table.LookupName(L"Taper Right");
		CheckGrid(taperRight, [](float x, float y) {
			const float curve = powf(1.f - x, 4.f) * (1.f - 1.2f*x + 2.f*x*x);
			return 0.5f + (y - 0.5f) * (0.385f + 0.615f * curve);
		}, "Incorrect Taper Right curve");
		const EdgeSample rightEdges[] = {
			{600, 87, 705}, {1120, 240, 549}, {1165, 242, 546},
			{1637, 257, 532}, {1677, 257, 532}
		};
		for (const auto& sample : rightEdges)
		{
			const float x = (sample.x - 531.f) / 1275.f;
			const float top = 31.f + 364.f * taperRight.topFunc(x);
			const float bottom = 395.f + 364.f * taperRight.bottomFunc(x);
			Require(fabsf(top - sample.top) <= 5.f && fabsf(bottom - sample.bottom) <= 5.f,
				"Taper Right differs from DOS edges");
		}
		const auto& archDown = table.LookupName(L"Arch Down");
		CheckGrid(archDown, [](float x, float y) {
			const float z = 2.f*x - 1.f;
			const float drop = 0.235f * (1.f - 0.75f*z*z - 0.25f*z*z*z*z);
			return (y + drop) / 1.235f;
		}, "Incorrect Arch Down profile");
		// Baselines along the straight stems and the final a in arch-down.png.
		for (const PointF& sample : { PointF(545, 716), PointF(568, 719), PointF(639, 728),
			PointF(1088, 757), PointF(1159, 757), PointF(1255, 757), PointF(1375, 751),
			PointF(1496, 746), PointF(1698, 728), PointF(1720, 725), PointF(1792, 716),
			PointF(1856, 707), PointF(1923, 696), PointF(1945, 690), PointF(2017, 675),
			PointF(2226, 617) })
		{
			const float x = (sample.X - 106.f) / 2121.f;
			const float baseline = 617.f + 596.f * archDown.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Arch Down differs from DOS baseline");
		}
		const auto& archUp = table.LookupName(L"Arch Up");
		CheckGrid(archUp, [](float x, float y) {
			const float z = 2.f*x - 1.f;
			const float offset = 0.235f * (0.75f*z*z + 0.25f*z*z*z*z);
			return (y + offset) / 1.235f;
		}, "Incorrect Arch Up profile");
		for (const PointF& sample : { PointF(547, 662), PointF(570, 659), PointF(641, 650),
			PointF(1090, 621), PointF(1161, 621), PointF(1257, 621), PointF(1377, 624),
			PointF(1498, 632), PointF(1700, 650), PointF(1722, 653), PointF(1794, 662),
			PointF(1858, 670), PointF(1925, 682), PointF(1947, 688), PointF(2019, 703),
			PointF(2228, 758) })
		{
			const float x = (sample.X - 108.f) / 2121.f;
			const float baseline = 760.f + 596.f * archUp.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Arch Up differs from DOS baseline");
		}
		const auto& advancingWave = table.LookupName(L"Advancing Wave");
		const auto waveProfile = [](float x, float y) {
			// On the 101-column grid the extrema occur at 18% and 82%.
			const float amplitude = 53.437065f;
			const float z = 1.f - 2.f*x;
			const float offset = (z - z*z*z) * (128.f + 80.f * powf(z, 4.f));
			return (627.f*y + amplitude + offset) / (627.f + 2.f*amplitude);
		};
		CheckGrid(advancingWave, waveProfile, "Incorrect Advancing Wave profile");
		for (const PointF& sample : { PointF(453, 758), PointF(522, 758), PointF(548, 755),
			PointF(620, 752), PointF(1095, 711), PointF(1167, 706), PointF(1200, 700),
			PointF(1270, 694), PointF(1324, 688), PointF(1398, 679), PointF(1452, 673),
			PointF(1520, 667), PointF(1738, 653), PointF(1762, 653), PointF(1836, 650),
			PointF(1901, 650), PointF(1974, 650), PointF(1997, 653), PointF(2072, 659),
			PointF(2294, 703) })
		{
			const float x = (sample.X - 60.f) / 2234.f;
			const float baseline = 704.f + 627.f * advancingWave.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Advancing Wave differs from DOS baseline");
		}
		const auto& recedingWave = table.LookupName(L"Receding Wave");
		CheckGrid(recedingWave, [waveProfile](float x, float y) {
			return waveProfile(1.f - x, y);
		}, "Incorrect Receding Wave profile");
		for (const PointF& sample : { PointF(442, 650), PointF(511, 650), PointF(537, 650),
			PointF(609, 653), PointF(1084, 694), PointF(1156, 703), PointF(1189, 706),
			PointF(1259, 714), PointF(1313, 720), PointF(1387, 726), PointF(1441, 732),
			PointF(1509, 738), PointF(1727, 755), PointF(1751, 755), PointF(1825, 758),
			PointF(1890, 758), PointF(1963, 755), PointF(1986, 755), PointF(2061, 750),
			PointF(2283, 706) })
		{
			const float x = (sample.X - 49.f) / 2234.f;
			const float baseline = 704.f + 627.f * recedingWave.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Receding Wave differs from DOS baseline");
		}
		const auto& ribbon = table.LookupName(L"Ribbon");
		// FNV-1a over the 257 pairs of 14-bit unit coordinates from dos-curves.cjs.
		unsigned int hash = 2166136261u;
		for (int i = 0; i <= 256; ++i)
		{
			const float x = i / 256.f;
			const float top = ribbon.topFunc(x);
			const float bottom = 1.f + ribbon.bottomFunc(x);
			Require(0.f <= top && top < bottom && bottom <= 1.f, "Invalid Ribbon span");
			hash = (hash ^ static_cast<unsigned int>(top * 16384)) * 16777619u;
			hash = (hash ^ static_cast<unsigned int>(bottom * 16384)) * 16777619u;
		}
		Require(hash == 0x3dbb0910u, "Ribbon differs from DOS curve table");
		CheckGrid(ribbon, [&ribbon](float x, float y) {
			const float position = x * 256;
			const float left = floorf(position) / 256;
			const float right = ceilf(position) / 256;
			const float a = ribbon.topFunc(left)*(1-y) + (1 + ribbon.bottomFunc(left))*y;
			const float b = ribbon.topFunc(right)*(1-y) + (1 + ribbon.bottomFunc(right))*y;
			return a + (b-a)*(position - floorf(position));
		}, "Incorrect Ribbon profile");
		for (const PointF& sample : { PointF(874, 197), PointF(900, 194), PointF(918, 194), PointF(1109, 203),
			PointF(1130, 203), PointF(1158, 203), PointF(1700, 144), PointF(1722, 135),
			PointF(1750, 123) })
		{
			const float x = (sample.X - 430.f) / 1464.f;
			const float top = 31.f + 732.f * ribbon.topFunc(x);
			Require(fabsf(top - sample.Y) <= 3.f, "Ribbon differs from DOS top edge");
		}
		for (const PointF& sample : { PointF(700, 627), PointF(734, 618), PointF(750, 612), PointF(780, 606),
			PointF(798, 603), PointF(948, 588), PointF(1109, 591), PointF(1130, 591),
			PointF(1158, 591), PointF(1177, 594), PointF(1226, 597), PointF(1260, 597),
			PointF(1308, 600), PointF(1343, 600), PointF(1390, 603), PointF(1490, 600),
			PointF(1532, 597), PointF(1548, 597), PointF(1596, 591), PointF(1640, 583),
			PointF(1686, 574), PointF(1700, 568), PointF(1722, 562), PointF(1750, 556),
			PointF(1850, 512), PointF(1870, 500), PointF(1894, 486) })
		{
			const float x = (sample.X - 430.f) / 1464.f;
			const float baseline = 31.f + 732.f * (1.f + ribbon.bottomFunc(x));
			Require(fabsf(baseline - sample.Y) <= 3.f, "Ribbon differs from DOS baseline");
		}
		const auto& rectangle = table.LookupName(L"Rectangle");
		CheckGrid(rectangle, [](float, float y) { return y; }, "Rectangle deforms fitted text");
		// DOS stems share a baseline at y=710 and a cap line at y=72.
		// Normalize once across the entire line, just as ScaleToFit does.
		const float top = rectangle.topFunc(0.f);
		const float span = 1.f + rectangle.bottomFunc(0.f) - top;
		Require(span > 0.f, "Collapsed or inverted Rectangle");
		for (int column : { 530, 600, 1082, 1158, 1188, 1262, 1316, 1390, 1446,
			1520, 1761, 1835, 1904, 1976, 2004, 2078, 2303 })
		{
			const float x = (column - 29.f) / 2275.f;
			const float baseline = 72.f + 638.f * (1.f + rectangle.bottomFunc(x) - top) / span;
			Require(fabsf(baseline - 710.f) < 0.5f, "Rectangle differs from DOS baseline");
		}
		Require(table.GetCount() >= 17 && table.NameAt(16) == L"Concave Up",
			"Concave Up missing from shape selector");
		const auto& concaveUp = table.LookupName(L"Concave Up");
		CheckGrid(concaveUp, [](float x, float y) {
			const float u = 4.f*x*(1.f - x);
			return y * (1.f - 0.375f * u * (1.25f - 0.25f*u));
		}, "Incorrect Concave Up profile");
		for (const PointF& sample : { PointF(602, 562), PointF(625, 556), PointF(690, 539),
			PointF(1100, 483), PointF(1160, 483), PointF(1188, 483), PointF(1250, 483),
			PointF(1296, 486), PointF(1359, 492), PointF(1405, 495), PointF(1467, 503),
			PointF(1651, 539), PointF(1674, 544), PointF(1733, 562), PointF(1794, 582),
			PointF(1857, 606), PointF(1876, 615), PointF(1910, 626), PointF(1940, 641),
			PointF(2090, 726), PointF(2132, 755) })
		{
			const float x = (sample.X - 205.f) / 1927.f;
			const float baseline = 483.f + 456.f * concaveUp.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Concave Up differs from DOS baseline");
		}
		Require(table.GetCount() >= 18 && table.NameAt(17) == L"Concave Down",
			"Concave Down missing from shape selector");
		const auto& concaveDown = table.LookupName(L"Concave Down");
		CheckGrid(concaveDown, [](float x, float y) {
			const float u = 4.f*x*(1.f - x);
			return y + (1.f - y) * 0.375f * u * (1.25f - 0.25f*u);
		}, "Incorrect Concave Down profile");
		for (const PointF& sample : { PointF(786, 266), PointF(800, 269), PointF(828, 275),
			PointF(847, 278), PointF(1097, 301), PointF(1120, 301), PointF(1144, 301),
			PointF(1161, 304), PointF(1876, 169), PointF(1890, 163), PointF(1910, 157),
			PointF(1925, 152), PointF(1940, 143) })
		{
			const float x = (sample.X - 205.f) / 1927.f;
			const float cap = 301.5f + 456.f * concaveDown.topFunc(x);
			Require(fabsf(cap - sample.Y) <= 3.f, "Concave Down differs from DOS top edge");
		}
		Require(table.GetCount() >= 19 && table.NameAt(18) == L"Convex Up",
			"Convex Up missing from shape selector");
		const auto& convexUp = table.LookupName(L"Convex Up");
		CheckGrid(convexUp, [](float x, float y) {
			const float z = 2.f*x - 1.f;
			const float cap = z*z * (224.f + 36.f*z*z);
			return y + (1.f - y) * cap / 721.f;
		}, "Incorrect Convex Up profile");
		for (const PointF& sample : { PointF(716, 67), PointF(730, 64), PointF(750, 64),
			PointF(770, 61), PointF(792, 58), PointF(1083, 34), PointF(1096, 34),
			PointF(1120, 31), PointF(1144, 31), PointF(1159, 31), PointF(2004, 163),
			PointF(2020, 169), PointF(2040, 178), PointF(2060, 184), PointF(2079, 190) })
		{
			const float x = (sample.X - 30.f) / 2275.f;
			const float cap = 292.f + 461.f * convexUp.topFunc(x);
			Require(fabsf(cap - sample.Y) <= 3.f, "Convex Up differs from DOS top edge");
		}
		Require(table.GetCount() >= 20 && table.NameAt(19) == L"Convex Down",
			"Convex Down missing from shape selector");
		const auto& convexDown = table.LookupName(L"Convex Down");
		CheckGrid(convexDown, [](float x, float y) {
			const float z = 2.f*x - 1.f;
			const float q = z*z;
			const float height = 721.f - q * (220.f + q * (10.f + 40.f*q));
			return y * height / 721.f;
		}, "Incorrect Convex Down profile");
		for (const PointF& sample : { PointF(505, 672), PointF(527, 678), PointF(550, 684), PointF(603, 696),
			PointF(1085, 752), PointF(1120, 752), PointF(1161, 752), PointF(1190, 752),
			PointF(1265, 749), PointF(1318, 749), PointF(1393, 743), PointF(1449, 740),
			PointF(1524, 731), PointF(1741, 696), PointF(1763, 690), PointF(1838, 672),
			PointF(1906, 655), PointF(1980, 631), PointF(2006, 623), PointF(2040, 611),
			PointF(2081, 596), PointF(2250, 514), PointF(2306, 482) })
		{
			const float x = (sample.X - 32.f) / 2275.f;
			const float baseline = 482.f + 451.f * convexDown.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Convex Down differs from DOS baseline");
		}
		Require(table.GetCount() >= 21 && table.NameAt(20) == L"Double Concave",
			"Double Concave missing from shape selector");
		const auto& doubleConcave = table.LookupName(L"Double Concave");
		CheckGrid(doubleConcave, [](float x, float y) {
			const float u = 4.f*x*(1.f - x);
			const float inset = (5.f / 18.f) * u * (1.25f - 0.25f*u);
			return inset + y * (1.f - 2.f*inset);
		}, "Incorrect Double Concave profile");
		for (const PointF& sample : { PointF(445, 78), PointF(845, 207), PointF(870, 213),
			PointF(898, 216), PointF(1104, 234), PointF(1130, 234), PointF(1156, 234),
			PointF(1743, 137), PointF(1769, 125), PointF(1796, 113) })
		{
			const float x = (sample.X - 368.f) / 1587.f;
			const float cap = 234.f + 321.f * doubleConcave.topFunc(x);
			Require(fabsf(cap - sample.Y) <= 5.f, "Double Concave differs from DOS top edge");
		}
		for (const PointF& sample : { PointF(445, 713), PointF(695, 614), PointF(714, 608),
			PointF(741, 602), PointF(767, 596), PointF(932, 570), PointF(1104, 555),
			PointF(1130, 555), PointF(1156, 555), PointF(1175, 555), PointF(1227, 555),
			PointF(1265, 558), PointF(1317, 561), PointF(1355, 564), PointF(1407, 570),
			PointF(1561, 596), PointF(1576, 602), PointF(1628, 614), PointF(1677, 628),
			PointF(1729, 646), PointF(1743, 652), PointF(1769, 661), PointF(1796, 672),
			PointF(1910, 728), PointF(1955, 754) })
		{
			const float x = (sample.X - 368.f) / 1587.f;
			const float baseline = 555.f + 321.f * doubleConcave.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Double Concave differs from DOS baseline");
		}
		Require(table.GetCount() >= 22 && table.NameAt(21) == L"Double Convex",
			"Double Convex missing from shape selector");
		const auto& doubleConvex = table.LookupName(L"Double Convex");
		CheckGrid(doubleConvex, [](float x, float y) {
			const float z = 2.f*x - 1.f;
			const float inset = z*z * (106.f + 26.f*z*z) / 720.f;
			return inset + y * (1.f - 2.f*inset);
		}, "Incorrect Double Convex profile");
		for (const PointF& sample : { PointF(180, 125), PointF(714, 46), PointF(740, 46),
			PointF(770, 43), PointF(789, 40), PointF(1080, 28), PointF(1120, 28),
			PointF(1156, 28), PointF(2001, 93), PointF(2020, 99), PointF(2040, 102),
			PointF(2060, 105), PointF(2076, 108) })
		{
			const float x = (sample.X - 27.f) / 2275.f;
			const float cap = 161.f + 456.f * doubleConvex.topFunc(x);
			Require(fabsf(cap - sample.Y) <= 3.f, "Double Convex differs from DOS top edge");
		}
		for (const PointF& sample : { PointF(500, 710), PointF(522, 713), PointF(550, 716),
			PointF(598, 722), PointF(1080, 749), PointF(1120, 749), PointF(1156, 749),
			PointF(1185, 749), PointF(1260, 749), PointF(1313, 746), PointF(1388, 746),
			PointF(1444, 743), PointF(1519, 737), PointF(1736, 722), PointF(1758, 719),
			PointF(1833, 710), PointF(1901, 702), PointF(1975, 690), PointF(2001, 684),
			PointF(2076, 672), PointF(2250, 631), PointF(2301, 617) })
		{
			const float x = (sample.X - 27.f) / 2275.f;
			const float baseline = 617.f + 456.f * doubleConvex.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Double Convex differs from DOS baseline");
		}
		Require(table.GetCount() >= 23 && table.NameAt(22) == L"Eye", "Eye missing from shape selector");
		const auto& eye = table.LookupName(L"Eye");
		CheckGrid(eye, [](float x, float y) {
			const float height = 4.f*x*(1.f - x);
			return (398.f - 26.f)/731.f*(1.f - height) + y*height;
		}, "Incorrect Eye profile");
		for (const PointF& sample : {
			PointF(303, 395), PointF(825, 84), PointF(850, 75), PointF(880, 67),
			PointF(1105, 28), PointF(1130, 28), PointF(1162, 26), PointF(1805, 225),
			PointF(1820, 234), PointF(1840, 245), PointF(1862, 263), PointF(2036, 398) })
		{
			const float x = (sample.X - 303.f)/1733.f;
			Require(fabsf(26.f + 731.f*eye.topFunc(x) - sample.Y) <= 4.f, "Eye differs from DOS top edge");
		}
		for (const PointF& sample : {
			PointF(303, 400), PointF(380, 458), PointF(420, 491), PointF(606, 608),
			PointF(660, 634), PointF(710, 655), PointF(739, 669), PointF(915, 725),
			PointF(1105, 754), PointF(1162, 757), PointF(1240, 754), PointF(1342, 743),
			PointF(1438, 722), PointF(1604, 666), PointF(1679, 634), PointF(1731, 608),
			PointF(1787, 576), PointF(1840, 543), PointF(1970, 450), PointF(2036, 400) })
		{
			const float x = (sample.X - 303.f)/1733.f;
			Require(fabsf(757.f + 731.f*eye.bottomFunc(x) - sample.Y) <= 4.f, "Eye differs from DOS baseline");
		}
		Require(table.GetCount() >= 24 && table.NameAt(23) == L"Over Paisley",
			"Over Paisley missing from shape selector");
		const auto& overPaisley = table.LookupName(L"Over Paisley");
		CheckGrid(overPaisley, [&overPaisley](float x, float y) {
			const float top = 769.f + 400.f*overPaisley.topFunc(x);
			const float bottom = 769.f + 400.f*(1.f + overPaisley.bottomFunc(x));
			Require(bottom >= top, "Over Paisley edges cross");
			if (x == 0.f || x == 1.f)
				Require(fabsf(bottom - top) < 0.001f, "Open Over Paisley tip");
			// Minimum cap height on the 1% grid, in DOS coordinates.
			return (top + y*(bottom - top) - 25.485525f) / (769.f - 25.485525f);
		}, "Incorrect Over Paisley profile");
		for (const PointF& sample : {
			PointF(351, 769), PointF(380, 706), PointF(400, 665), PointF(425, 626),
			PointF(450, 582), PointF(475, 544), PointF(842, 201), PointF(870, 184),
			PointF(896, 169), PointF(1104, 78), PointF(1130, 72), PointF(1161, 64),
			PointF(1767, 87), PointF(1795, 102), PointF(1820, 116), PointF(1982, 409) })
		{
			const float x = (sample.X - 351.f)/1631.f;
			const float top = 769.f + 400.f*overPaisley.topFunc(x);
			Require(fabsf(top - sample.Y) <= 6.f, "Over Paisley differs from DOS top edge");
		}
		for (const PointF& sample : {
			PointF(380, 725), PointF(400, 690), PointF(450, 628), PointF(475, 596),
			PointF(550, 520), PointF(580, 499), PointF(620, 473), PointF(660, 450),
			PointF(690, 435), PointF(710, 423), PointF(760, 406), PointF(896, 368),
			PointF(920, 365), PointF(1040, 359), PointF(1104, 362), PointF(1161, 365),
			PointF(1183, 368), PointF(1236, 376), PointF(1275, 382), PointF(1325, 391),
			PointF(1366, 400), PointF(1420, 411), PointF(1577, 453), PointF(1591, 458),
			PointF(1648, 473), PointF(1698, 485), PointF(1749, 496), PointF(1767, 502),
			PointF(1795, 505), PointF(1820, 508), PointF(1895, 514), PointF(1940, 494) })
		{
			const float x = (sample.X - 351.f)/1631.f;
			const float baseline = 769.f + 400.f*(1.f + overPaisley.bottomFunc(x));
			Require(fabsf(baseline - sample.Y) <= 6.f, "Over Paisley differs from DOS baseline");
		}
		Require(table.GetCount() >= 25 && table.NameAt(24) == L"Under Paisley",
			"Under Paisley missing from shape selector");
		const auto& underPaisley = table.LookupName(L"Under Paisley");
		CheckGrid(underPaisley, [&overPaisley](float x, float y) {
			const float top = 769.f + 400.f*overPaisley.topFunc(1.f - x);
			const float bottom = 769.f + 400.f*(1.f + overPaisley.bottomFunc(1.f - x));
			return (769.f - (bottom + y*(top - bottom))) / (769.f - 25.485525f);
		}, "Under Paisley does not rotate the Over Paisley envelope");
		// Rotate the DOS edge coordinates around the fitted midline at y=394.
		for (const PointF& sample : {
			PointF(420, 283), PointF(440, 275), PointF(450, 275), PointF(465, 278),
			PointF(837, 357), PointF(864, 363), PointF(890, 368), PointF(1099, 412),
			PointF(1125, 418), PointF(1156, 421), PointF(1762, 278), PointF(1790, 254),
			PointF(1815, 231), PointF(1977, 25) })
		{
			const float x = (sample.X - 346.f)/1631.f;
			const float top = 788.f - 769.f + 400.f*(underPaisley.topFunc(x) - 1.f);
			Require(fabsf(top - sample.Y) <= 7.f, "Under Paisley differs from DOS top edge");
		}
		for (const PointF& sample : {
			PointF(420, 596), PointF(440, 625), PointF(450, 631), PointF(465, 640),
			PointF(620, 725), PointF(640, 728), PointF(680, 740), PointF(705, 746),
			PointF(730, 749), PointF(756, 754), PointF(890, 757), PointF(924, 760),
			PointF(1005, 757), PointF(1099, 737), PointF(1125, 731), PointF(1156, 725),
			PointF(1178, 719), PointF(1200, 710), PointF(1230, 705), PointF(1269, 690),
			PointF(1300, 678), PointF(1321, 669), PointF(1361, 652), PointF(1390, 637),
			PointF(1415, 625), PointF(1450, 602), PointF(1500, 578), PointF(1550, 546),
			PointF(1572, 529), PointF(1587, 517), PointF(1610, 502), PointF(1642, 473),
			PointF(1691, 432), PointF(1710, 414), PointF(1744, 376), PointF(1762, 359),
			PointF(1790, 326), PointF(1815, 294), PointF(1834, 265), PointF(1850, 250),
			PointF(1880, 206), PointF(1900, 171) })
		{
			const float x = (sample.X - 346.f)/1631.f;
			const float baseline = 788.f - 769.f + 400.f*underPaisley.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 7.f, "Under Paisley differs from DOS baseline");
		}
		Require(table.GetCount() >= 26 && table.NameAt(25) == L"Teardrop",
			"Teardrop missing from shape selector");
		const auto& teardrop = table.LookupName(L"Teardrop");
		CheckGrid(teardrop, [](float x, float y) {
			const double z = 2.0*x - 1.0;
			const double z2 = z*z;
			const double radius = x*x*sqrt(1.0 - x) * (1068 + 267*z2 - 217*z2*z2
				+ z*(149 - 277*z2 + 738*z2*z2));
			// Maximum lower radius on the 1% grid, before fitting.
			return float((1.035 + (2.035*y - 1.035)*radius/358.309368) / 2.035);
		}, "Incorrect Teardrop profile");
		for (const PointF& sample : {
			PointF(346, 395), PointF(380, 392), PointF(425, 392), PointF(460, 386),
			PointF(495, 386), PointF(520, 386), PointF(837, 313), PointF(864, 304),
			PointF(890, 295), PointF(1099, 219), PointF(1125, 210), PointF(1156, 201),
			PointF(1762, 25), PointF(1790, 28), PointF(1815, 34) })
		{
			const float x = (sample.X - 346.f)/1631.f;
			const float top = 24.f + 730.f*teardrop.topFunc(x);
			Require(fabsf(top - sample.Y) <= 6.f, "Teardrop differs from DOS top edge");
		}
		for (const PointF& sample : {
			PointF(346, 397), PointF(380, 397), PointF(425, 400), PointF(460, 403),
			PointF(495, 403), PointF(520, 403), PointF(550, 408), PointF(600, 420),
			PointF(650, 426), PointF(685, 435), PointF(705, 441), PointF(730, 447),
			PointF(756, 452), PointF(890, 488), PointF(924, 502), PointF(1040, 537),
			PointF(1099, 564), PointF(1125, 573), PointF(1156, 581), PointF(1178, 590),
			PointF(1200, 599), PointF(1230, 611), PointF(1269, 625), PointF(1300, 637),
			PointF(1321, 646), PointF(1361, 661), PointF(1390, 669), PointF(1415, 678),
			PointF(1520, 713), PointF(1550, 722), PointF(1572, 728), PointF(1587, 734),
			PointF(1610, 740), PointF(1642, 746), PointF(1691, 751), PointF(1710, 754),
			PointF(1744, 754), PointF(1762, 751), PointF(1790, 749), PointF(1815, 743),
			PointF(1880, 716), PointF(1920, 661), PointF(1940, 628), PointF(1960, 564),
			PointF(1970, 514) })
		{
			const float x = (sample.X - 346.f)/1631.f;
			const float baseline = 754.f + 730.f*teardrop.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 9.f, "Teardrop differs from DOS baseline");
		}
		Require(table.GetCount() >= 27 && table.NameAt(26) == L"Kinky Ribbon",
			"Kinky Ribbon missing from shape selector");
		const auto& kinkyRibbon = table.LookupName(L"Kinky Ribbon");
		CheckGrid(kinkyRibbon, [](float x, float y) {
			const double z = 2.0*x - 1.0;
			const double u = z*z;
			const double center = 89.1 + z*(36 - 201.7*u + 219.1*u*u - 87.1*u*u*u);
			const double height = 64.8 + 113.6*u - 110.2*u*u + 42.6*u*u*u;
			return float((center + (y - 0.5)*height) / 178.2);
		}, "Incorrect Kinky Ribbon profile");
		for (const PointF& sample : {
			PointF(32, 71), PointF(40, 69), PointF(45, 68), PointF(188, 53),
			PointF(198, 53), PointF(208, 53), PointF(286, 61), PointF(296, 62),
			PointF(306, 65), PointF(532, 30), PointF(540, 27), PointF(552, 24) })
		{
			const float x = (sample.X - 5.f)/606.f;
			const float top = 63.6f + 64.8f*kinkyRibbon.topFunc(x);
			Require(fabsf(top - sample.Y) <= 3.f, "Kinky Ribbon differs from DOS top edge");
		}
		for (const PointF& sample : {
			PointF(32, 179), PointF(40, 177), PointF(45, 175), PointF(90, 161),
			PointF(110, 154), PointF(120, 152), PointF(131, 149), PointF(137, 147),
			PointF(145, 145), PointF(157, 142), PointF(208, 129), PointF(220, 128),
			PointF(245, 125), PointF(255, 125), PointF(286, 124), PointF(296, 125),
			PointF(306, 127), PointF(314, 129), PointF(325, 131), PointF(334, 133),
			PointF(348, 135), PointF(358, 136), PointF(368, 138), PointF(383, 139),
			PointF(393, 139), PointF(403, 140), PointF(430, 140), PointF(441, 139),
			PointF(454, 138), PointF(461, 138), PointF(467, 137), PointF(479, 136),
			PointF(487, 135), PointF(505, 133), PointF(515, 133), PointF(525, 131),
			PointF(532, 130), PointF(540, 129), PointF(552, 127), PointF(590, 121),
			PointF(600, 120), PointF(611, 118) })
		{
			const float x = (sample.X - 5.f)/606.f;
			const float baseline = 128.4f + 64.8f*kinkyRibbon.bottomFunc(x);
			Require(fabsf(baseline - sample.Y) <= 3.f, "Kinky Ribbon differs from DOS baseline");
		}
		Require(argc <= 28, "Expected up to 27 PNG paths (see tests/shapes/README.md)");
		if (argc >= 2)
			Render(right, argv[1]);
		if (argc >= 3)
			Render(left, argv[2]);
		if (argc >= 4)
			Render(rightFlag, argv[3]);
		if (argc >= 5)
			Render(leftFlag, argv[4]);
		if (argc >= 6)
			Render(slashUp, argv[5]);
		if (argc >= 7)
			Render(slashDown, argv[6]);
		if (argc >= 8)
			Render(taperUp, argv[7]);
		if (argc >= 9)
			Render(taperDown, argv[8]);
		if (argc >= 10)
			Render(taperLeft, argv[9], 712);
		if (argc >= 11)
			Render(taperRight, argv[10], 725);
		if (argc >= 12)
			Render(archDown, argv[11], 1072);
		if (argc >= 13)
			Render(archUp, argv[12], 1028);
		if (argc >= 14)
			Render(advancingWave, argv[13], 1070);
		if (argc >= 15)
			Render(recedingWave, argv[14], 1091);
		if (argc >= 16)
			Render(ribbon, argv[15], 875);
		if (argc >= 17)
			Render(rectangle, argv[16], 1247);
		if (argc >= 18)
			Render(concaveUp, argv[17], 939);
		if (argc >= 19)
			Render(concaveDown, argv[18], 1015);
		if (argc >= 20)
			Render(convexUp, argv[19], 1104);
		if (argc >= 21)
			Render(convexDown, argv[20], 1119);
		if (argc >= 22)
			Render(doubleConcave, argv[21], 833);
		if (argc >= 23)
			Render(doubleConvex, argv[22], 1114);
		if (argc >= 24)
			Render(eye, argv[23], 841);
		if (argc >= 25)
			Render(overPaisley, argv[24], 822);
		if (argc >= 26)
			Render(underPaisley, argv[25], 787);
		if (argc >= 27)
			Render(teardrop, argv[26], 793);
		if (argc == 28)
			Render(kinkyRibbon, argv[27], 1388);
		puts("All 27 shapes passed (505 points each)");
	}
	catch (const std::exception& error)
	{
		fprintf(stderr, "%s\n", error.what());
		status = 1;
	}
	GdiplusShutdown(token);
	return status;
}
