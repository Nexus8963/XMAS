#include "geometry.hpp"
#include <cmath>

namespace xmas {

namespace {

// ============================================================================
//  Festive PBR Materials Palette
// ============================================================================
const Material MAT_GOLD_BRIGHT  = {{1.00f, 0.80f, 0.28f}, 0.94f, 0.16f, 0.04f};
const Material MAT_GOLD_RICH    = {{0.92f, 0.68f, 0.18f}, 0.92f, 0.22f, 0.02f};
const Material MAT_GOLD_ANTIQUE = {{0.76f, 0.54f, 0.14f}, 0.88f, 0.30f, 0.00f};
const Material MAT_GOLD_STAR    = {{1.00f, 0.78f, 0.20f}, 0.94f, 0.14f, 0.16f};
const Material MAT_SILVER       = {{0.90f, 0.93f, 0.98f}, 0.92f, 0.15f, 0.03f};

const Material MAT_CRIMSON      = {{0.76f, 0.06f, 0.09f}, 0.12f, 0.34f, 0.00f};
const Material MAT_SANTA_RED    = {{0.84f, 0.07f, 0.09f}, 0.05f, 0.55f, 0.00f};
const Material MAT_VELVET_RED   = {{0.54f, 0.04f, 0.07f}, 0.05f, 0.68f, 0.00f};
const Material MAT_FUR_WHITE    = {{0.96f, 0.95f, 0.93f}, 0.00f, 0.85f, 0.02f};
const Material MAT_SKIN         = {{0.96f, 0.76f, 0.64f}, 0.00f, 0.55f, 0.00f};
const Material MAT_CHEEK        = {{0.95f, 0.48f, 0.46f}, 0.00f, 0.50f, 0.00f};
const Material MAT_BLACK_LEATHER= {{0.09f, 0.09f, 0.11f}, 0.18f, 0.28f, 0.00f};
const Material MAT_BURLAP       = {{0.58f, 0.41f, 0.24f}, 0.00f, 0.82f, 0.00f};

const Material MAT_DEER_BROWN   = {{0.50f, 0.30f, 0.16f}, 0.04f, 0.56f, 0.00f};
const Material MAT_DEER_CREAM   = {{0.82f, 0.70f, 0.54f}, 0.02f, 0.65f, 0.00f};
const Material MAT_ANTLER       = {{0.84f, 0.76f, 0.62f}, 0.06f, 0.46f, 0.00f};
const Material MAT_HOOF         = {{0.14f, 0.11f, 0.10f}, 0.15f, 0.35f, 0.00f};
const Material MAT_RUDOLPH_NOSE = {{1.00f, 0.03f, 0.02f}, 0.08f, 0.15f, 1.45f};

const Material MAT_PINE_GREEN   = {{0.07f, 0.34f, 0.14f}, 0.04f, 0.62f, 0.00f};
const Material MAT_PINE_BRIGHT  = {{0.10f, 0.44f, 0.18f}, 0.05f, 0.55f, 0.00f};

const Material MAT_WARM_BULB    = {{1.00f, 0.78f, 0.22f}, 0.08f, 0.15f, 1.35f};
const Material MAT_RUBY_BULB    = {{1.00f, 0.05f, 0.05f}, 0.08f, 0.15f, 1.25f};
const Material MAT_EMERALD_BULB = {{0.06f, 0.92f, 0.24f}, 0.08f, 0.15f, 1.15f};

const Material MAT_GIFT_GREEN   = {{0.08f, 0.52f, 0.22f}, 0.15f, 0.32f, 0.00f};
const Material MAT_GIFT_BLUE    = {{0.10f, 0.30f, 0.72f}, 0.18f, 0.30f, 0.00f};
const Material MAT_GIFT_PURPLE  = {{0.48f, 0.14f, 0.62f}, 0.18f, 0.32f, 0.00f};
const Material MAT_GIFT_RED     = {{0.82f, 0.10f, 0.14f}, 0.15f, 0.32f, 0.00f};
const Material MAT_GIFT_IVORY   = {{0.95f, 0.92f, 0.84f}, 0.10f, 0.38f, 0.00f};

// Ice crystal materials for 3D snowflakes
const Material MAT_SNOW_CORE    = {{0.92f, 0.97f, 1.00f}, 0.38f, 0.12f, 0.18f};
const Material MAT_SNOW_TIP     = {{0.76f, 0.92f, 1.00f}, 0.48f, 0.08f, 0.28f};

// Village Square, Snow-Laden Fir Trees & Cozy Nordic Wooden Houses
const Material MAT_SNOW_GROUND  = {{0.54f, 0.64f, 0.80f}, 0.02f, 0.82f, 0.01f};
const Material MAT_SNOW_ROOF    = {{0.68f, 0.76f, 0.90f}, 0.02f, 0.74f, 0.02f};
const Material MAT_COBBLE_A     = {{0.24f, 0.26f, 0.32f}, 0.06f, 0.58f, 0.00f};
const Material MAT_COBBLE_B     = {{0.33f, 0.31f, 0.30f}, 0.06f, 0.54f, 0.00f};
const Material MAT_STONE_CURB   = {{0.40f, 0.42f, 0.47f}, 0.05f, 0.64f, 0.00f};
const Material MAT_WOOD_WARM    = {{0.42f, 0.23f, 0.12f}, 0.03f, 0.68f, 0.00f};
const Material MAT_WOOD_DARK    = {{0.19f, 0.11f, 0.06f}, 0.04f, 0.70f, 0.00f};
const Material MAT_WOOD_FALU    = {{0.48f, 0.10f, 0.09f}, 0.03f, 0.66f, 0.00f};
const Material MAT_IRON_DARK    = {{0.09f, 0.10f, 0.13f}, 0.75f, 0.34f, 0.00f};
const Material MAT_WINDOW_GLOW  = {{1.00f, 0.28f, 0.02f}, 0.04f, 0.15f, 1.50f};
const Material MAT_LANTERN_GLOW = {{1.00f, 0.33f, 0.03f}, 0.04f, 0.15f, 1.55f};
const Material MAT_FIR_DARK     = {{0.035f, 0.18f, 0.09f}, 0.02f, 0.76f, 0.00f};
const Material MAT_FIR_MID      = {{0.055f, 0.24f, 0.12f}, 0.02f, 0.72f, 0.00f};

// Hot cocoa, gingerbread & market stall materials
const Material MAT_COCOA_DARK   = {{0.16f, 0.07f, 0.03f}, 0.08f, 0.22f, 0.00f};
const Material MAT_GINGERBREAD  = {{0.62f, 0.31f, 0.10f}, 0.02f, 0.72f, 0.00f};
const Material MAT_COPPER       = {{0.86f, 0.44f, 0.22f}, 0.90f, 0.20f, 0.02f};
const Material MAT_MUG_CREAM    = {{0.94f, 0.89f, 0.78f}, 0.06f, 0.24f, 0.00f};
const Material MAT_STEAM        = {{0.92f, 0.95f, 1.00f}, 0.00f, 0.92f, 0.24f};

// Villager winter coats, scarves, hats, snowballs & chimney smoke
const Material MAT_COAT_BLUE    = {{0.14f, 0.42f, 0.78f}, 0.02f, 0.68f, 0.00f};
const Material MAT_COAT_GREEN   = {{0.12f, 0.48f, 0.28f}, 0.02f, 0.68f, 0.00f};
const Material MAT_COAT_BERRY   = {{0.68f, 0.12f, 0.26f}, 0.02f, 0.66f, 0.00f};
const Material MAT_COAT_CAMEL   = {{0.56f, 0.38f, 0.20f}, 0.02f, 0.72f, 0.00f};
const Material MAT_COAT_NAVY    = {{0.11f, 0.17f, 0.34f}, 0.03f, 0.70f, 0.00f};
const Material MAT_COAT_TEAL    = {{0.14f, 0.36f, 0.40f}, 0.02f, 0.68f, 0.00f};
const Material MAT_COAT_PLUM    = {{0.42f, 0.14f, 0.34f}, 0.02f, 0.68f, 0.00f};
const Material MAT_SCARF_GOLD   = {{0.92f, 0.72f, 0.18f}, 0.02f, 0.75f, 0.00f};
const Material MAT_PANTS_DARK   = {{0.14f, 0.15f, 0.19f}, 0.03f, 0.76f, 0.00f};
const Material MAT_SNOWBALL     = {{0.96f, 0.98f, 1.00f}, 0.02f, 0.60f, 0.12f};
const Material MAT_SMOKE        = {{0.66f, 0.70f, 0.78f}, 0.00f, 0.95f, 0.08f};

// ============================================================================
//  Curve Helpers: Centripetal Catmull-Rom & Seamless Rounded Limb Joints
// ============================================================================
void sampleCatmullRom(const std::vector<Vec3>& ctrl, int subStepsPerSeg,
                      float rStart, float rEnd,
                      std::vector<Vec3>& outPts, std::vector<float>& outRadii) {
    outPts.clear();
    outRadii.clear();
    const int n = static_cast<int>(ctrl.size());
    if (n < 2) return;

    auto getCtrl = [&](int idx) -> Vec3 {
        if (idx < 0) return ctrl[0] * 2.0f - ctrl[1];
        if (idx >= n) return ctrl[n - 1] * 2.0f - ctrl[n - 2];
        return ctrl[idx];
    };

    const int totalSteps = (n - 1) * subStepsPerSeg;
    outPts.reserve(totalSteps + 1);
    outRadii.reserve(totalSteps + 1);

    for (int seg = 0; seg < n - 1; ++seg) {
        Vec3 p0 = getCtrl(seg - 1);
        Vec3 p1 = getCtrl(seg);
        Vec3 p2 = getCtrl(seg + 1);
        Vec3 p3 = getCtrl(seg + 2);

        float t0 = 0.0f;
        float t1 = t0 + std::sqrt(std::max(length(p1 - p0), 1e-4f));
        float t2 = t1 + std::sqrt(std::max(length(p2 - p1), 1e-4f));
        float t3 = t2 + std::sqrt(std::max(length(p3 - p2), 1e-4f));

        int kMax = (seg == n - 2) ? subStepsPerSeg : (subStepsPerSeg - 1);
        for (int k = 0; k <= kMax; ++k) {
            float u = static_cast<float>(k) / subStepsPerSeg;
            float t = t1 + u * (t2 - t1);

            Vec3 a1 = p0 * ((t1 - t) / (t1 - t0)) + p1 * ((t - t0) / (t1 - t0));
            Vec3 a2 = p1 * ((t2 - t) / (t2 - t1)) + p2 * ((t - t1) / (t2 - t1));
            Vec3 a3 = p2 * ((t3 - t) / (t3 - t2)) + p3 * ((t - t2) / (t3 - t2));

            Vec3 b1 = a1 * ((t2 - t) / (t2 - t0)) + a2 * ((t - t0) / (t2 - t0));
            Vec3 b2 = a2 * ((t3 - t) / (t3 - t1)) + a3 * ((t - t1) / (t3 - t1));

            Vec3 c  = b1 * ((t2 - t) / (t2 - t1)) + b2 * ((t - t1) / (t2 - t1));

            float frac = static_cast<float>(seg * subStepsPerSeg + k) / static_cast<float>(totalSteps);
            outPts.push_back(c);
            outRadii.push_back(rStart + (rEnd - rStart) * frac);
        }
    }
}

void addSmoothJointLimb(MeshBuilder& mb, const Vec3& a, const Vec3& joint, const Vec3& b,
                        float rA, float rJoint, float rB, float filletFrac,
                        int bendRings, int segs, const Material& mat,
                        bool capStart = true, bool capEnd = true) {
    // Seamless rounded-corner bend: upper segment -> quadratic Bezier knee/elbow fillet -> lower segment
    Vec3 jIn  = lerp(joint, a, filletFrac);
    Vec3 jOut = lerp(joint, b, filletFrac);
    float rIn  = rJoint + (rA - rJoint) * filletFrac;
    float rOut = rJoint + (rB - rJoint) * filletFrac;

    std::vector<Vec3>  pts;
    std::vector<float> rads;
    pts.reserve(bendRings + 5);
    rads.reserve(bendRings + 5);

    pts.push_back(a);
    rads.push_back(rA);
    pts.push_back(lerp(a, jIn, 0.5f));
    rads.push_back(0.5f * (rA + rIn));

    for (int i = 0; i <= bendRings; ++i) {
        float t = static_cast<float>(i) / bendRings;
        float u = 1.0f - t;
        Vec3 p  = jIn * (u * u) + joint * (2.0f * u * t) + jOut * (t * t);
        float r = rIn * (u * u) + rJoint * (2.0f * u * t) + rOut * (t * t);
        pts.push_back(p);
        rads.push_back(r);
    }

    pts.push_back(lerp(jOut, b, 0.5f));
    rads.push_back(0.5f * (rOut + rB));
    pts.push_back(b);
    rads.push_back(rB);

    mb.addSmoothTube(pts, rads, segs, mat, capStart, capEnd);
}

// Orients local +Y cleanly along 'dir' centered at 'pos' (for flush cuffs, mittens & collars)
Mat4 alignDirMat(const Vec3& pos, const Vec3& dir) {
    Vec3 yAxis = normalize(dir);
    Vec3 ref   = (std::fabs(yAxis.y) < 0.9f) ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    Vec3 xAxis = normalize(cross(ref, yAxis));
    Vec3 zAxis = cross(xAxis, yAxis);
    Mat4 xf = Mat4::identity();
    xf.at(0, 0) = xAxis.x; xf.at(0, 1) = xAxis.y; xf.at(0, 2) = xAxis.z;
    xf.at(1, 0) = yAxis.x; xf.at(1, 1) = yAxis.y; xf.at(1, 2) = yAxis.z;
    xf.at(2, 0) = zAxis.x; xf.at(2, 1) = zAxis.y; xf.at(2, 2) = zAxis.z;
    xf.at(3, 0) = pos.x;   xf.at(3, 1) = pos.y;   xf.at(3, 2) = pos.z;
    return xf;
}

// ============================================================================
//  Helper: Helical twisted golden pole
// ============================================================================
void addTwistedPole(MeshBuilder& mb, Vec3 basePos, float height, float radius,
                    int turns, int steps, const Material& matMain, const Material& matAccent) {
    // Core rod
    mb.addCylinder(radius * 0.78f, radius * 0.78f, basePos.y, basePos.y + height, 10,
                   Mat4::translate({basePos.x, 0.0f, basePos.z}), matMain, false, false);

    // Continuous smooth spiral golden ribbon wrapping seamlessly around the pole
    float spiralR = radius * 0.95f;
    float tubeR   = radius * 0.34f;
    std::vector<Vec3>  pts(steps + 1);
    std::vector<float> rads(steps + 1, tubeR);
    for (int i = 0; i <= steps; ++i) {
        float t = static_cast<float>(i) / steps;
        float a = t * turns * TWO_PI;
        pts[i] = {basePos.x + std::cos(a) * spiralR, basePos.y + t * height, basePos.z + std::sin(a) * spiralR};
    }
    mb.addSmoothTube(pts, rads, 8, matAccent, false, false);

    // Decorative top & bottom gold rings
    mb.addTorus(radius * 1.35f, radius * 0.42f, 12, 8,
                Mat4::translate({basePos.x, basePos.y + 0.05f, basePos.z}), MAT_GOLD_BRIGHT);
    mb.addTorus(radius * 1.35f, radius * 0.42f, 12, 8,
                Mat4::translate({basePos.x, basePos.y + height - 0.05f, basePos.z}), MAT_GOLD_BRIGHT);
}

// ============================================================================
//  Helper: Wrapped Christmas Present with ribbons and 3D bow
// ============================================================================
void addGiftBox(MeshBuilder& mb, Vec3 pos, Vec3 size, float yaw,
                const Material& boxMat, const Material& ribbonMat) {
    Mat4 xf = Mat4::translate({pos.x, pos.y + size.y * 0.5f, pos.z}) * Mat4::rotateY(yaw);
    Vec3 hs = size * 0.5f;

    // Main wrapped box
    mb.addBox(hs, xf, boxMat);
    // Slightly overhanging lid for crisp silhouette
    mb.addBox({hs.x * 1.04f, hs.y * 0.16f, hs.z * 1.04f},
              xf * Mat4::translate({0.0f, hs.y * 0.88f, 0.0f}), boxMat);

    // Metallic cross ribbons
    float rw = std::min(hs.x, hs.z) * 0.24f;
    mb.addBox({rw, hs.y * 1.05f, hs.z * 1.065f}, xf, ribbonMat);
    mb.addBox({hs.x * 1.065f, hs.y * 1.05f, rw}, xf, ribbonMat);

    // 3D Sculpted Bow on top (4 curved loops + central knot)
    Vec3 bowTop = {0.0f, hs.y * 1.04f, 0.0f};
    float loopR = std::min(hs.x, hs.z) * 0.34f;
    float tubeR = loopR * 0.26f;
    mb.addEllipsoid({tubeR * 1.25f, tubeR * 1.1f, tubeR * 1.25f},
                    xf * Mat4::translate(bowTop), 8, 6, ribbonMat);
    for (int i = 0; i < 4; ++i) {
        float ang = i * HALF_PI + PI * 0.25f;
        Mat4 loopXf = xf * Mat4::translate(bowTop + Vec3{0.0f, loopR * 0.42f, 0.0f})
                         * Mat4::rotateY(ang)
                         * Mat4::translate({loopR * 0.85f, 0.0f, 0.0f})
                         * Mat4::rotateZ(0.45f)
                         * Mat4::rotateX(HALF_PI);
        mb.addTorus(loopR * 0.72f, tubeR, 12, 6, loopXf, ribbonMat);
    }
}

// ============================================================================
//  Helper: Miniature Ornamented Christmas Tree on the carousel
// ============================================================================
void addMiniChristmasTree(MeshBuilder& mb, Vec3 basePos, float scale) {
    Mat4 root = Mat4::translate(basePos) * Mat4::scale(scale);
    // Golden pot / planter
    mb.addCylinder(0.18f, 0.24f, 0.0f, 0.28f, 14, root, MAT_GOLD_RICH);
    mb.addTorus(0.24f, 0.03f, 16, 8, root * Mat4::translate({0.0f, 0.28f, 0.0f}), MAT_GOLD_BRIGHT);
    // Trunk
    mb.addCylinder(0.08f, 0.06f, 0.25f, 0.48f, 10, root, MAT_DEER_BROWN);

    // 4 layered pine tiers
    struct Tier { float y0, y1, r; };
    const Tier tiers[4] = {
        {0.40f, 0.92f, 0.48f},
        {0.76f, 1.24f, 0.39f},
        {1.08f, 1.50f, 0.29f},
        {1.34f, 1.72f, 0.18f},
    };
    for (int t = 0; t < 4; ++t) {
        const Material& pm = (t % 2 == 0) ? MAT_PINE_GREEN : MAT_PINE_BRIGHT;
        mb.addCylinder(tiers[t].r, 0.02f, tiers[t].y0, tiers[t].y1, 14, root, pm);

        // Glowing miniature ornaments around the bottom rim of each tier
        int nOrbs = 7 - t;
        for (int k = 0; k < nOrbs; ++k) {
            float a = (static_cast<float>(k) / nOrbs) * TWO_PI + t * 0.55f;
            Vec3 op = {std::cos(a) * tiers[t].r * 0.92f, tiers[t].y0 + 0.06f, std::sin(a) * tiers[t].r * 0.92f};
            const Material& om = (k % 3 == 0) ? MAT_WARM_BULB : ((k % 3 == 1) ? MAT_RUBY_BULB : MAT_GOLD_BRIGHT);
            mb.addEllipsoid({0.045f, 0.045f, 0.045f}, root * Mat4::translate(op), 8, 6, om);
        }
    }
    // Star on top of mini tree
    mb.addEllipsoid({0.08f, 0.11f, 0.04f}, root * Mat4::translate({0.0f, 1.76f, 0.0f}), 8, 6, MAT_GOLD_STAR);
    mb.addEllipsoid({0.11f, 0.08f, 0.04f}, root * Mat4::translate({0.0f, 1.76f, 0.0f}), 8, 6, MAT_GOLD_STAR);
}

// ============================================================================
//  Helper: 3D Beveled Golden Bethlehem Star Finial
// ============================================================================
void addGoldenStar3D(MeshBuilder& mb, Vec3 center, float outerR, float innerR, float depth, int points) {
    Vec3 frontApex = center + Vec3{0.0f, 0.0f,  depth};
    Vec3 backApex  = center + Vec3{0.0f, 0.0f, -depth};
    int total = points * 2;
    for (int i = 0; i < total; ++i) {
        int next = (i + 1) % total;
        float a0 = static_cast<float>(i) / total * TWO_PI + HALF_PI;
        float a1 = static_cast<float>(next) / total * TWO_PI + HALF_PI;
        float r0 = (i % 2 == 0) ? outerR : innerR;
        float r1 = (next % 2 == 0) ? outerR : innerR;
        Vec3 p0 = center + Vec3{std::cos(a0) * r0, std::sin(a0) * r0, 0.0f};
        Vec3 p1 = center + Vec3{std::cos(a1) * r1, std::sin(a1) * r1, 0.0f};
        // Front faceted triangle
        mb.addFlatTri(frontApex, p0, p1, MAT_GOLD_STAR);
        // Back faceted triangle
        mb.addFlatTri(backApex, p1, p0, MAT_GOLD_STAR);
    }
}

// ============================================================================
//  1. ORNATE GOLDEN CAROUSEL STRUCTURE + PRESENTS + MINI TREE
// ============================================================================
MeshData buildCarouselBase() {
    MeshBuilder mb;

    // --- Tiered Golden Base Plinth ---
    // Lowest wide gilded plinth
    mb.addCylinder(2.68f, 2.62f, -1.42f, -1.26f, 48, Mat4::identity(), MAT_GOLD_ANTIQUE);
    // Mid ornate red-velvet frieze band with golden moldings
    mb.addCylinder(2.56f, 2.56f, -1.26f, -1.06f, 48, Mat4::identity(), MAT_VELVET_RED);
    mb.addTorus(2.58f, 0.055f, 48, 10, Mat4::translate({0.0f, -1.26f, 0.0f}), MAT_GOLD_BRIGHT);
    mb.addTorus(2.54f, 0.060f, 48, 10, Mat4::translate({0.0f, -1.04f, 0.0f}), MAT_GOLD_BRIGHT);

    // Main circular deck (rich crimson velvet with concentric inlaid gold rings)
    mb.addCylinder(2.48f, 2.48f, -1.06f, -0.98f, 48, Mat4::identity(), MAT_CRIMSON);
    mb.addCylinder(2.15f, 2.15f, -0.98f, -0.965f, 48, Mat4::identity(), MAT_GOLD_RICH);
    mb.addCylinder(2.04f, 2.04f, -0.965f, -0.955f, 48, Mat4::identity(), MAT_VELVET_RED);
    mb.addCylinder(1.12f, 1.12f, -0.955f, -0.945f, 36, Mat4::identity(), MAT_GOLD_BRIGHT);
    mb.addCylinder(0.98f, 0.98f, -0.945f, -0.938f, 36, Mat4::identity(), MAT_CRIMSON);

    // Radial inlaid golden sunburst spokes on the deck
    for (int i = 0; i < 12; ++i) {
        float a = i * (TWO_PI / 12.0f);
        Mat4 spokeXf = Mat4::rotateY(a) * Mat4::translate({1.58f, -0.955f, 0.0f});
        mb.addBox({0.54f, 0.014f, 0.045f}, spokeXf, MAT_GOLD_BRIGHT);
    }

    // Glowing festive bulbs & golden medallions around base frieze
    for (int i = 0; i < 24; ++i) {
        float a = i * (TWO_PI / 24.0f);
        float c = std::cos(a), s = std::sin(a);
        // Golden socket + warm bulb on base skirt
        mb.addEllipsoid({0.06f, 0.06f, 0.06f},
                        Mat4::translate({c * 2.57f, -1.16f, s * 2.57f}), 8, 6, MAT_GOLD_BRIGHT);
        if (i % 2 == 0) {
            mb.addEllipsoid({0.048f, 0.048f, 0.048f},
                            Mat4::translate({c * 2.61f, -1.16f, s * 2.61f}), 8, 6, MAT_WARM_BULB);
        }
        // Decorative low golden balustrade beads around outer deck edge
        mb.addCylinder(0.032f, 0.025f, -0.98f, -0.78f, 8,
                       Mat4::translate({c * 2.38f, 0.0f, s * 2.38f}), MAT_GOLD_RICH);
        mb.addEllipsoid({0.042f, 0.042f, 0.042f},
                        Mat4::translate({c * 2.38f, -0.76f, s * 2.38f}), 8, 6, MAT_GOLD_BRIGHT);
    }
    mb.addTorus(2.38f, 0.028f, 48, 8, Mat4::translate({0.0f, -0.82f, 0.0f}), MAT_GOLD_BRIGHT);

    // --- Central Ornate Fluted Golden Column ---
    // Pedestal base
    mb.addCylinder(0.68f, 0.56f, -0.94f, -0.68f, 24, Mat4::identity(), MAT_GOLD_RICH);
    mb.addTorus(0.62f, 0.065f, 24, 10, Mat4::translate({0.0f, -0.68f, 0.0f}), MAT_GOLD_BRIGHT);
    // Main column shaft
    mb.addCylinder(0.42f, 0.38f, -0.68f, 1.56f, 24, Mat4::identity(), MAT_GOLD_RICH);
    // 12 vertical golden flutes / ribs around central column
    for (int i = 0; i < 12; ++i) {
        float a = i * (TWO_PI / 12.0f);
        float c = std::cos(a), s = std::sin(a);
        mb.addCylinder(0.055f, 0.048f, -0.64f, 1.52f, 8,
                       Mat4::translate({c * 0.40f, 0.0f, s * 0.40f}), MAT_GOLD_BRIGHT, false, false);
    }
    // Ornate middle baroque crown/collar on central column
    mb.addTorus(0.49f, 0.085f, 24, 10, Mat4::translate({0.0f, 0.38f, 0.0f}), MAT_GOLD_BRIGHT);
    mb.addCylinder(0.50f, 0.50f, 0.22f, 0.54f, 16, Mat4::identity(), MAT_CRIMSON);
    mb.addTorus(0.50f, 0.045f, 24, 8, Mat4::translate({0.0f, 0.22f, 0.0f}), MAT_GOLD_BRIGHT);
    mb.addTorus(0.50f, 0.045f, 24, 8, Mat4::translate({0.0f, 0.54f, 0.0f}), MAT_GOLD_BRIGHT);
    // Capital flaring into canopy
    mb.addCylinder(0.42f, 0.72f, 1.44f, 1.66f, 24, Mat4::identity(), MAT_GOLD_BRIGHT);

    // --- 6 Spiraled Golden Carousel Poles ---
    for (int i = 0; i < 6; ++i) {
        float a = i * (TWO_PI / 6.0f) + PI / 6.0f;
        Vec3 pBase = {std::cos(a) * 2.18f, -0.98f, std::sin(a) * 2.18f};
        addTwistedPole(mb, pBase, 2.52f, 0.055f, 5, 36, MAT_GOLD_RICH, MAT_GOLD_BRIGHT);
    }

    // --- 3 Fixed Vertical Golden Poles for the Prancing Reindeer ---
    // Anchored solidly from the carousel deck (-0.98) straight into the canopy ceiling (+1.54)
    // so the reindeer glide smoothly up & down along them with zero exposed pole ends!
    struct DeerPoleSpec { float angleDeg, radius; };
    const DeerPoleSpec deerPoles[3] = {
        { 46.0f, 1.66f},
        { 84.0f, 1.44f},
        {122.0f, 1.62f},
    };
    for (const auto& dp : deerPoles) {
        float a = dp.angleDeg * PI / 180.0f;
        float px = std::cos(a) * dp.radius;
        float pz = std::sin(a) * dp.radius;
        mb.addCylinder(0.028f, 0.028f, -0.98f, 1.54f, 12,
                       Mat4::translate({px, 0.0f, pz}), MAT_GOLD_BRIGHT, false, false);
        // Decorative brass mounting collars on deck floor & canopy ceiling
        mb.addTorus(0.044f, 0.018f, 12, 6, Mat4::translate({px, -0.96f, pz}), MAT_GOLD_BRIGHT);
        mb.addTorus(0.044f, 0.018f, 12, 6, Mat4::translate({px,  1.50f, pz}), MAT_GOLD_BRIGHT);
    }

    // --- Ornate Canopy / Pavilion Roof ---
    // Lower golden cornice ring & crimson-gold scalloped fascia
    mb.addCylinder(2.54f, 2.58f, 1.48f, 1.72f, 48, Mat4::identity(), MAT_GOLD_RICH);
    mb.addCylinder(2.59f, 2.59f, 1.54f, 1.66f, 48, Mat4::identity(), MAT_CRIMSON);
    mb.addTorus(2.58f, 0.055f, 48, 10, Mat4::translate({0.0f, 1.72f, 0.0f}), MAT_GOLD_BRIGHT);
    mb.addTorus(2.54f, 0.048f, 48, 10, Mat4::translate({0.0f, 1.48f, 0.0f}), MAT_GOLD_BRIGHT);

    // Underside golden ceiling plate (visible from low camera angles)
    mb.addCylinder(2.48f, 2.48f, 1.50f, 1.54f, 36, Mat4::identity(), MAT_GOLD_ANTIQUE);

    // Scalloped golden drape / tassels hanging along canopy rim + 24 glowing fairy bulbs!
    for (int i = 0; i < 24; ++i) {
        float a = i * (TWO_PI / 24.0f);
        float c = std::cos(a), s = std::sin(a);
        // Hanging gold scallop lobe
        mb.addEllipsoid({0.14f, 0.13f, 0.05f},
                        Mat4::translate({c * 2.53f, 1.42f, s * 2.53f}) * Mat4::rotateY(-a + HALF_PI),
                        8, 6, (i % 2 == 0) ? MAT_GOLD_BRIGHT : MAT_CRIMSON);
        // Little dangling golden bead/tassel
        mb.addEllipsoid({0.036f, 0.052f, 0.036f},
                        Mat4::translate({c * 2.53f, 1.28f, s * 2.53f}), 6, 6, MAT_GOLD_BRIGHT);

        // Glowing Christmas fairy light bulb along the upper cornice!
        const Material& bulbMat = (i % 4 == 0) ? MAT_WARM_BULB
                                : (i % 4 == 1) ? MAT_RUBY_BULB
                                : (i % 4 == 2) ? MAT_WARM_BULB
                                               : MAT_EMERALD_BULB;
        mb.addEllipsoid({0.056f, 0.056f, 0.056f},
                        Mat4::translate({c * 2.63f, 1.60f, s * 2.63f}), 8, 6, bulbMat);
    }

    // 12-Segment Curved Tent / Pavilion Canopy Dome (alternating Royal Gold & Deep Crimson)
    constexpr int PANELS = 12;
    constexpr int RINGS  = 8;
    auto canopyProfile = [](float t, float& outR, float& outY) {
        // Concave graceful bell-tent curve from (R=2.58, Y=1.72) up to (R=0.14, Y=2.66)
        float inv = 1.0f - t;
        outR = 0.12f + 2.46f * std::pow(inv, 1.18f);
        outY = 1.72f + 0.96f * std::sin(t * HALF_PI) + 0.08f * std::sin(t * PI);
    };

    for (int p = 0; p < PANELS; ++p) {
        float a0 = p * (TWO_PI / PANELS);
        float a1 = (p + 1) * (TWO_PI / PANELS);
        const Material& panelMat = (p % 2 == 0) ? MAT_GOLD_BRIGHT : MAT_CRIMSON;

        for (int r = 0; r < RINGS; ++r) {
            float t0 = static_cast<float>(r) / RINGS;
            float t1 = static_cast<float>(r + 1) / RINGS;
            float r0, y0, r1, y1;
            canopyProfile(t0, r0, y0);
            canopyProfile(t1, r1, y1);

            // Slight outward puff in the middle of each panel for lush tent-roof feel
            float am = 0.5f * (a0 + a1);
            float puff0 = r0 * 1.022f;
            float puff1 = r1 * 1.022f;

            Vec3 bl = {std::cos(a0) * r0, y0, std::sin(a0) * r0};
            Vec3 bm = {std::cos(am) * puff0, y0, std::sin(am) * puff0};
            Vec3 br = {std::cos(a1) * r0, y0, std::sin(a1) * r0};

            Vec3 tl = {std::cos(a0) * r1, y1, std::sin(a0) * r1};
            Vec3 tm = {std::cos(am) * puff1, y1, std::sin(am) * puff1};
            Vec3 tr = {std::cos(a1) * r1, y1, std::sin(a1) * r1};

            // Winding outward (+up/+out)
            mb.addFlatQuad(bl, tl, tm, bm, panelMat);
            mb.addFlatQuad(bm, tm, tr, br, panelMat);
        }

        // Continuous seamless gleaming golden rib along the seam between panels
        {
            constexpr int RIB_STEPS = 14;
            std::vector<Vec3>  ribPts(RIB_STEPS + 1);
            std::vector<float> ribRads(RIB_STEPS + 1);
            for (int r = 0; r <= RIB_STEPS; ++r) {
                float t = static_cast<float>(r) / RIB_STEPS;
                float rad, y;
                canopyProfile(t, rad, y);
                ribPts[r]  = {std::cos(a0) * (rad + 0.02f), y + 0.015f, std::sin(a0) * (rad + 0.02f)};
                ribRads[r] = 0.036f - 0.010f * t;
            }
            mb.addSmoothTube(ribPts, ribRads, 8, MAT_GOLD_BRIGHT, false, false);
        }
    }

    // --- Spire Finial Base (classic 5-point golden star sits snugly on top as MeshId::CarouselStar) ---
    mb.addCylinder(0.20f, 0.12f, 2.64f, 2.82f, 16, Mat4::identity(), MAT_GOLD_BRIGHT);
    mb.addEllipsoid({0.14f, 0.12f, 0.14f}, Mat4::translate({0.0f, 2.84f, 0.0f}), 12, 8, MAT_GOLD_BRIGHT);
    mb.addCylinder(0.048f, 0.032f, 2.88f, 3.06f, 10, Mat4::identity(), MAT_GOLD_BRIGHT);

    // --- Wrapped Christmas Presents & Miniature Tree arranged around the carousel deck ---
    // Note: Sleigh is centered near angle 0 deg, reindeer stretch around +42 deg .. +132 deg.
    // Place lush clusters of presents & a festive mini tree across +165 deg .. +325 deg
    // plus small presents nestled around the central pillar!
    const float deckY = -0.95f;

    // Miniature decorated Christmas tree at ~228 deg, radius 1.50
    float treeAng = 228.0f * PI / 180.0f;
    addMiniChristmasTree(mb, {std::cos(treeAng) * 1.48f, deckY, std::sin(treeAng) * 1.48f}, 0.92f);

    struct GiftSpec {
        float angleDeg;
        float radius;
        float yOff;
        Vec3 size;
        float yaw;
        const Material* box;
        const Material* ribbon;
    };
    const GiftSpec gifts[] = {
        // Cluster around the mini Christmas tree (175° - 275°)
        {178.0f, 1.56f, 0.00f, {0.42f, 0.34f, 0.38f}, 0.35f, &MAT_GIFT_RED,    &MAT_GOLD_BRIGHT},
        {194.0f, 1.72f, 0.00f, {0.32f, 0.44f, 0.32f}, 0.90f, &MAT_GIFT_GREEN,  &MAT_GOLD_BRIGHT},
        {186.0f, 1.54f, 0.34f, {0.26f, 0.22f, 0.26f}, 0.15f, &MAT_GIFT_IVORY,  &MAT_GIFT_RED},
        {208.0f, 1.88f, 0.00f, {0.34f, 0.28f, 0.30f}, 1.20f, &MAT_GIFT_BLUE,   &MAT_SILVER},
        {254.0f, 1.78f, 0.00f, {0.44f, 0.32f, 0.38f}, 0.55f, &MAT_GIFT_PURPLE, &MAT_GOLD_BRIGHT},
        {266.0f, 1.42f, 0.00f, {0.34f, 0.42f, 0.34f}, 0.10f, &MAT_GIFT_GREEN,  &MAT_GIFT_RED},
        {258.0f, 1.76f, 0.32f, {0.24f, 0.20f, 0.24f}, 1.05f, &MAT_GIFT_RED,    &MAT_GOLD_BRIGHT},
        // Festive gift stack trailing behind Santa's sleigh (295° - 332°)
        {298.0f, 1.62f, 0.00f, {0.46f, 0.36f, 0.40f}, 0.72f, &MAT_GIFT_BLUE,   &MAT_GOLD_BRIGHT},
        {314.0f, 1.76f, 0.00f, {0.34f, 0.30f, 0.34f}, 0.25f, &MAT_GIFT_IVORY,  &MAT_GIFT_GREEN},
        {304.0f, 1.62f, 0.36f, {0.28f, 0.24f, 0.26f}, 1.35f, &MAT_GIFT_RED,    &MAT_SILVER},
        // Cozy presents tucked near the central golden column
        { 30.0f, 0.88f, 0.00f, {0.28f, 0.24f, 0.28f}, 0.40f, &MAT_GIFT_GREEN,  &MAT_GOLD_BRIGHT},
        {115.0f, 0.90f, 0.00f, {0.30f, 0.26f, 0.26f}, 0.85f, &MAT_GIFT_PURPLE, &MAT_SILVER},
        {215.0f, 0.92f, 0.00f, {0.32f, 0.24f, 0.30f}, 0.18f, &MAT_GIFT_RED,    &MAT_GOLD_BRIGHT},
        {325.0f, 0.90f, 0.00f, {0.26f, 0.28f, 0.26f}, 0.62f, &MAT_GIFT_BLUE,   &MAT_GOLD_BRIGHT},
    };
    for (const auto& g : gifts) {
        float a = g.angleDeg * PI / 180.0f;
        Vec3 pos = {std::cos(a) * g.radius, deckY + g.yOff, std::sin(a) * g.radius};
        addGiftBox(mb, pos, g.size, g.yaw, *g.box, *g.ribbon);
    }

    return mb.data;
}

// ============================================================================
//  2. SANTA CLAUS IN HIS ORNATE CRIMSON & GOLD SLEIGH
//     Local space: forward = +Z, up = +Y, right = +X, base rests at y = 0
// ============================================================================
MeshData buildSantaSleigh() {
    MeshBuilder mb;

    // --- Twin Continuous Forged Golden Curved Runners (left x=-0.34, right x=+0.34) ---
    for (int side = -1; side <= 1; side += 2) {
        float x = side * 0.34f;
        // Smooth centripetal Catmull-Rom runner flowing continuously from rear tail to front scroll
        const std::vector<Vec3> ctrlPts = {
            {x, 0.075f, -0.62f},
            {x, 0.042f, -0.35f},
            {x, 0.040f,  0.15f},
            {x, 0.062f,  0.52f},
            {x, 0.165f,  0.72f},
            {x, 0.320f,  0.80f},
            {x, 0.420f,  0.73f},
            {x, 0.380f,  0.63f},
        };
        std::vector<Vec3>  runnerPts;
        std::vector<float> runnerRads;
        sampleCatmullRom(ctrlPts, 5, 0.033f, 0.028f, runnerPts, runnerRads);
        mb.addSmoothTube(runnerPts, runnerRads, 10, MAT_GOLD_BRIGHT, true, true);

        // Decorative rear & front scroll tip finials seamlessly capping the runner ends
        mb.addEllipsoid({0.036f, 0.036f, 0.036f}, Mat4::translate(ctrlPts.front()), 8, 6, MAT_GOLD_BRIGHT);
        mb.addEllipsoid({0.044f, 0.044f, 0.044f}, Mat4::translate(ctrlPts.back()),  10, 8, MAT_GOLD_BRIGHT);

        // Gently curved gilded struts connecting runner seamlessly to sleigh body
        addSmoothJointLimb(mb, {x, 0.045f, -0.40f}, {x * 0.98f, 0.16f, -0.42f}, {x * 0.92f, 0.27f, -0.35f},
                           0.028f, 0.025f, 0.026f, 0.45f, 6, 8, MAT_GOLD_RICH);
        addSmoothJointLimb(mb, {x, 0.040f,  0.02f}, {x * 0.98f, 0.15f,  0.02f}, {x * 0.92f, 0.27f,  0.02f},
                           0.028f, 0.025f, 0.026f, 0.45f, 6, 8, MAT_GOLD_RICH);
        addSmoothJointLimb(mb, {x, 0.055f,  0.40f}, {x * 0.98f, 0.17f,  0.43f}, {x * 0.92f, 0.28f,  0.37f},
                           0.028f, 0.025f, 0.026f, 0.45f, 6, 8, MAT_GOLD_RICH);

        // Smooth decorative gold collar rings where struts join the runner
        mb.addEllipsoid({0.038f, 0.038f, 0.038f}, Mat4::translate({x, 0.048f, -0.40f}), 8, 6, MAT_GOLD_BRIGHT);
        mb.addEllipsoid({0.038f, 0.038f, 0.038f}, Mat4::translate({x, 0.042f,  0.02f}), 8, 6, MAT_GOLD_BRIGHT);
        mb.addEllipsoid({0.038f, 0.038f, 0.038f}, Mat4::translate({x, 0.058f,  0.40f}), 8, 6, MAT_GOLD_BRIGHT);
    }
    // Crossbars between runners with subtle arch & smooth joint collars
    mb.addTube({-0.34f, 0.16f, -0.41f}, {0.34f, 0.16f, -0.41f}, 0.023f, 0.023f, 8, MAT_GOLD_RICH);
    mb.addTube({-0.34f, 0.16f,  0.41f}, {0.34f, 0.16f,  0.41f}, 0.023f, 0.023f, 8, MAT_GOLD_RICH);

    // --- Ornate Crimson Sleigh Body ---
    // Floor pan
    mb.addBox({0.34f, 0.05f, 0.56f}, Mat4::translate({0.0f, 0.26f, -0.02f}), MAT_CRIMSON);
    // Flared curved dashboard front
    mb.addBox({0.33f, 0.18f, 0.05f},
              Mat4::translate({0.0f, 0.42f, 0.54f}) * Mat4::rotateX(0.38f), MAT_CRIMSON);
    mb.addTube({-0.34f, 0.58f, 0.61f}, {0.34f, 0.58f, 0.61f}, 0.036f, 0.036f, 8, MAT_GOLD_BRIGHT);

    // High regal backrest curving backward
    mb.addBox({0.36f, 0.30f, 0.055f},
              Mat4::translate({0.0f, 0.54f, -0.58f}) * Mat4::rotateX(-0.24f), MAT_CRIMSON);
    mb.addTube({-0.37f, 0.84f, -0.66f}, {0.37f, 0.84f, -0.66f}, 0.042f, 0.042f, 10, MAT_GOLD_BRIGHT);
    mb.addEllipsoid({0.06f, 0.06f, 0.06f}, Mat4::translate({-0.38f, 0.84f, -0.66f}), 8, 6, MAT_GOLD_BRIGHT);
    mb.addEllipsoid({0.06f, 0.06f, 0.06f}, Mat4::translate({ 0.38f, 0.84f, -0.66f}), 8, 6, MAT_GOLD_BRIGHT);

    // Sweoping side panels with embossed golden top trim
    for (int side = -1; side <= 1; side += 2) {
        float x = side * 0.34f;
        // Back-half high side wall
        mb.addBox({0.045f, 0.24f, 0.28f}, Mat4::translate({x, 0.46f, -0.32f}), MAT_CRIMSON);
        // Front-half swept lower side wall
        mb.addBox({0.045f, 0.16f, 0.30f}, Mat4::translate({x, 0.40f,  0.22f}), MAT_CRIMSON);

        // Continuous swooping golden handrail trim along top edge of sleigh side
        const std::vector<Vec3> trimCtrl = {
            {x, 0.84f, -0.65f},
            {x, 0.68f, -0.38f},
            {x, 0.56f, -0.05f},
            {x, 0.50f,  0.28f},
            {x, 0.58f,  0.61f},
        };
        std::vector<Vec3>  trimPts;
        std::vector<float> trimRads;
        sampleCatmullRom(trimCtrl, 5, 0.038f, 0.036f, trimPts, trimRads);
        mb.addSmoothTube(trimPts, trimRads, 10, MAT_GOLD_BRIGHT, true, true);
        // Smooth front corner ball joining side rail into dashboard top rail
        mb.addEllipsoid({0.044f, 0.044f, 0.044f}, Mat4::translate({x, 0.58f, 0.61f}), 8, 6, MAT_GOLD_BRIGHT);
        // Decorative gold side filigree emblem
        mb.addTorus(0.11f, 0.022f, 14, 6,
                    Mat4::translate({x + side * 0.045f, 0.42f, -0.18f}) * Mat4::rotateZ(HALF_PI),
                    MAT_GOLD_BRIGHT);
    }

    // Plush velvet seat cushion
    mb.addBox({0.30f, 0.09f, 0.26f}, Mat4::translate({0.0f, 0.35f, 0.02f}), MAT_VELVET_RED);

    // --- Overflowing Sack of Toys tucked behind Santa ---
    mb.addEllipsoid({0.26f, 0.28f, 0.22f}, Mat4::translate({0.0f, 0.58f, -0.34f}), 14, 10, MAT_BURLAP);
    mb.addTorus(0.14f, 0.03f, 12, 6, Mat4::translate({0.0f, 0.80f, -0.34f}), MAT_GOLD_RICH);
    // Peeking colorful gifts out of the toy sack
    addGiftBox(mb, {-0.10f, 0.76f, -0.32f}, {0.16f, 0.16f, 0.16f}, 0.4f, MAT_GIFT_GREEN, MAT_GOLD_BRIGHT);
    addGiftBox(mb, { 0.11f, 0.78f, -0.36f}, {0.15f, 0.18f, 0.14f}, 1.1f, MAT_GIFT_BLUE,  MAT_SILVER);

    // --- SANTA CLAUS sitting proudly in the sleigh ---
    // Plump red coat torso & belly
    mb.addEllipsoid({0.25f, 0.27f, 0.23f}, Mat4::translate({0.0f, 0.64f, 0.06f}), 16, 12, MAT_SANTA_RED);
    // White fur vertical coat trim down the front & bottom hem
    mb.addBox({0.048f, 0.23f, 0.05f}, Mat4::translate({0.0f, 0.65f, 0.27f}), MAT_FUR_WHITE);
    mb.addTorus(0.24f, 0.055f, 18, 8, Mat4::translate({0.0f, 0.44f, 0.06f}), MAT_FUR_WHITE);

    // Black leather belt with gleaming gold buckle
    mb.addTorus(0.245f, 0.045f, 20, 8, Mat4::translate({0.0f, 0.59f, 0.06f}), MAT_BLACK_LEATHER);
    mb.addBox({0.065f, 0.065f, 0.035f}, Mat4::translate({0.0f, 0.59f, 0.305f}), MAT_GOLD_BRIGHT);
    mb.addBox({0.032f, 0.035f, 0.042f}, Mat4::translate({0.0f, 0.59f, 0.308f}), MAT_BLACK_LEATHER);

    // Fluffy white fur shoulder collar
    mb.addTorus(0.165f, 0.052f, 16, 8, Mat4::translate({0.0f, 0.87f, 0.06f}), MAT_FUR_WHITE);

    // Rosy Head
    Vec3 headCenter = {0.0f, 1.03f, 0.08f};
    mb.addEllipsoid({0.145f, 0.155f, 0.145f}, Mat4::translate(headCenter), 16, 12, MAT_SKIN);
    // Cute rosy nose & cheeks
    mb.addEllipsoid({0.034f, 0.028f, 0.038f}, Mat4::translate(headCenter + Vec3{0.0f, -0.01f, 0.145f}), 10, 8, MAT_CHEEK);
    mb.addEllipsoid({0.036f, 0.026f, 0.024f}, Mat4::translate(headCenter + Vec3{-0.075f, -0.02f, 0.118f}), 8, 6, MAT_CHEEK);
    mb.addEllipsoid({0.036f, 0.026f, 0.024f}, Mat4::translate(headCenter + Vec3{ 0.075f, -0.02f, 0.118f}), 8, 6, MAT_CHEEK);
    // Twinkling dark eyes
    mb.addEllipsoid({0.018f, 0.020f, 0.016f}, Mat4::translate(headCenter + Vec3{-0.052f, 0.035f, 0.128f}), 8, 6, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.018f, 0.020f, 0.016f}, Mat4::translate(headCenter + Vec3{ 0.052f, 0.035f, 0.128f}), 8, 6, MAT_BLACK_LEATHER);
    // Bushy white eyebrows
    mb.addEllipsoid({0.038f, 0.016f, 0.018f}, Mat4::translate(headCenter + Vec3{-0.052f, 0.068f, 0.128f}), 8, 6, MAT_FUR_WHITE);
    mb.addEllipsoid({0.038f, 0.016f, 0.018f}, Mat4::translate(headCenter + Vec3{ 0.052f, 0.068f, 0.128f}), 8, 6, MAT_FUR_WHITE);

    // Lush layered white beard & curled mustache
    mb.addEllipsoid({0.14f, 0.16f, 0.11f}, Mat4::translate(headCenter + Vec3{0.0f, -0.14f, 0.095f}), 14, 10, MAT_FUR_WHITE);
    mb.addEllipsoid({0.10f, 0.11f, 0.08f}, Mat4::translate(headCenter + Vec3{0.0f, -0.23f, 0.115f}), 12, 8, MAT_FUR_WHITE);
    mb.addEllipsoid({0.075f, 0.034f, 0.042f},
                    Mat4::translate(headCenter + Vec3{-0.055f, -0.048f, 0.140f}) * Mat4::rotateZ(0.28f),
                    10, 8, MAT_FUR_WHITE);
    mb.addEllipsoid({0.075f, 0.034f, 0.042f},
                    Mat4::translate(headCenter + Vec3{ 0.055f, -0.048f, 0.140f}) * Mat4::rotateZ(-0.28f),
                    10, 8, MAT_FUR_WHITE);

    // Classic Seamless Curved Santa Hat with thick white fur brim & fluffy pom-pom!
    mb.addTorus(0.142f, 0.044f, 20, 10,
                Mat4::translate(headCenter + Vec3{0.0f, 0.095f, -0.005f}) * Mat4::rotateX(-0.18f),
                MAT_FUR_WHITE);
    // Single continuous cubic-Bezier lofted hat body (zero seams/kinks from brim to pom-pom!)
    {
        const Vec3 p0 = headCenter + Vec3{0.00f, 0.088f, -0.005f};
        const Vec3 p1 = headCenter + Vec3{0.01f, 0.305f, -0.048f};
        const Vec3 p2 = headCenter + Vec3{0.10f, 0.385f, -0.185f};
        const Vec3 p3 = headCenter + Vec3{0.16f, 0.255f, -0.265f};

        auto evalPos = [&](float t) -> Vec3 {
            float u = 1.0f - t;
            return p0 * (u * u * u)
                 + p1 * (3.0f * u * u * t)
                 + p2 * (3.0f * u * t * t)
                 + p3 * (t * t * t);
        };
        auto evalTan = [&](float t) -> Vec3 {
            float u = 1.0f - t;
            Vec3 d = (p1 - p0) * (3.0f * u * u)
                   + (p2 - p1) * (6.0f * u * t)
                   + (p3 - p2) * (3.0f * t * t);
            return normalize(d);
        };

        constexpr int RINGS = 18;
        constexpr int SEGS  = 20;
        std::vector<Vec3> ringPos((RINGS + 1) * (SEGS + 1));
        std::vector<Vec3> ringRight(RINGS + 1);
        std::vector<Vec3> ringUp(RINGS + 1);

        Vec3 right = {1.0f, 0.0f, 0.0f};
        for (int i = 0; i <= RINGS; ++i) {
            float t = static_cast<float>(i) / RINGS;
            Vec3 c  = evalPos(t);
            Vec3 T  = evalTan(t);
            // Parallel-transport frame for twist-free continuous loft
            right   = normalize(right - T * dot(right, T));
            Vec3 up = normalize(cross(T, right));
            ringRight[i] = right;
            ringUp[i]    = up;

            float rad = 0.142f * std::pow(1.0f - t, 0.85f) + 0.014f * t;
            for (int j = 0; j <= SEGS; ++j) {
                float a = static_cast<float>(j) / SEGS * TWO_PI;
                Vec3 radial = right * std::cos(a) + up * std::sin(a);
                ringPos[i * (SEGS + 1) + j] = c + radial * rad;
            }
        }

        uint32_t base = static_cast<uint32_t>(mb.data.vertices.size());
        int stride = SEGS + 1;
        for (int i = 0; i <= RINGS; ++i) {
            int iPrev = std::max(0, i - 1);
            int iNext = std::min(RINGS, i + 1);
            for (int j = 0; j <= SEGS; ++j) {
                float a = static_cast<float>(j) / SEGS * TWO_PI;
                Vec3 dPda = ringRight[i] * (-std::sin(a)) + ringUp[i] * std::cos(a);
                Vec3 dPdt = ringPos[iNext * stride + j] - ringPos[iPrev * stride + j];
                Vec3 n    = normalize(cross(dPda, dPdt));
                mb.addVertex(ringPos[i * stride + j], n, MAT_SANTA_RED);
            }
        }
        for (int i = 0; i < RINGS; ++i) {
            for (int j = 0; j < SEGS; ++j) {
                uint32_t a0 = base + i * stride + j;
                uint32_t a1 = a0 + 1;
                uint32_t b0 = a0 + stride;
                uint32_t b1 = b0 + 1;
                mb.addTri(a0, a1, b0);
                mb.addTri(a1, b1, b0);
            }
        }
        // Fluffy white pom-pom sitting cleanly on the tapered tip
        mb.addEllipsoid({0.056f, 0.056f, 0.056f}, Mat4::translate(p3), 12, 10, MAT_FUR_WHITE);
    }

    // Santa's arms: emerging seamlessly from deep inside the red coat torso into flush fur cuffs & mittens!
    // Right arm holding reins
    Vec3 rShoulder = {0.135f, 0.775f, 0.065f};
    Vec3 rElbow    = {0.255f, 0.680f, 0.200f};
    Vec3 rHand     = {0.160f, 0.720f, 0.375f};
    addSmoothJointLimb(mb, rShoulder, rElbow, rHand, 0.084f, 0.064f, 0.052f, 0.48f, 8, 14, MAT_SANTA_RED, false, false);
    Vec3 rForeDir = normalize(rHand - rElbow);
    mb.addTorus(0.050f, 0.028f, 14, 8, alignDirMat(rHand, rForeDir), MAT_FUR_WHITE);
    mb.addEllipsoid({0.054f, 0.060f, 0.050f}, alignDirMat(rHand + rForeDir * 0.048f, rForeDir), 10, 8, MAT_BLACK_LEATHER);

    // Left arm raised in a jolly Christmas wave!
    Vec3 lShoulder = {-0.135f, 0.775f, 0.065f};
    Vec3 lElbow    = {-0.330f, 0.875f, 0.120f};
    Vec3 lHand     = {-0.375f, 1.060f, 0.160f};
    addSmoothJointLimb(mb, lShoulder, lElbow, lHand, 0.084f, 0.062f, 0.050f, 0.48f, 8, 14, MAT_SANTA_RED, false, false);
    Vec3 lForeDir = normalize(lHand - lElbow);
    mb.addTorus(0.048f, 0.028f, 14, 8, alignDirMat(lHand, lForeDir), MAT_FUR_WHITE);
    mb.addEllipsoid({0.052f, 0.060f, 0.048f}, alignDirMat(lHand + lForeDir * 0.048f, lForeDir), 10, 8, MAT_BLACK_LEATHER);

    // Gently sagging continuous golden reins sweeping forward from Santa's right hand!
    for (int side = -1; side <= 1; side += 2) {
        Vec3 r0 = rHand + rForeDir * 0.05f;
        Vec3 r2 = {side * 0.12f, 0.56f, 0.92f};
        Vec3 r1 = lerp(r0, r2, 0.5f) + Vec3{side * 0.02f, -0.065f, 0.0f};
        std::vector<Vec3>  reinPts(9);
        std::vector<float> reinRads(9, 0.012f);
        for (int k = 0; k <= 8; ++k) {
            float t = static_cast<float>(k) / 8.0f;
            float u = 1.0f - t;
            reinPts[k] = r0 * (u * u) + r1 * (2.0f * u * t) + r2 * (t * t);
        }
        mb.addSmoothTube(reinPts, reinRads, 6, MAT_GOLD_BRIGHT, true, true);
    }

    return mb.data;
}

// ============================================================================
//  3. PRANCING CAROUSEL REINDEER (regular or Rudolph with glowing red nose!)
//     Local space: forward = +Z, up = +Y, right = +X, hooves near y = 0
// ============================================================================
MeshData buildReindeer(bool isRudolph) {
    MeshBuilder mb;

    // (Vertical brass carousel pole is anchored directly to CarouselBase so the reindeer slides along it!)
    // --- Sculpted Torso (chestnut brown + lighter cream belly + cute white tail) ---
    mb.addEllipsoid({0.16f, 0.17f, 0.36f}, Mat4::translate({0.0f, 0.62f, 0.00f}), 16, 12, MAT_DEER_BROWN);
    mb.addEllipsoid({0.13f, 0.10f, 0.28f}, Mat4::translate({0.0f, 0.53f, 0.00f}), 12, 8, MAT_DEER_CREAM);
    // Chest muscle bulge
    mb.addEllipsoid({0.15f, 0.16f, 0.15f}, Mat4::translate({0.0f, 0.64f, 0.24f}), 12, 8, MAT_DEER_BROWN);
    // Fluffy stubby white tail
    mb.addEllipsoid({0.055f, 0.068f, 0.075f},
                    Mat4::translate({0.0f, 0.72f, -0.35f}) * Mat4::rotateX(0.45f), 10, 8, MAT_FUR_WHITE);

    // --- Festive Crimson & Gold Saddle Blanket ---
    mb.addEllipsoid({0.176f, 0.13f, 0.21f}, Mat4::translate({0.0f, 0.69f, -0.02f}), 14, 10, MAT_CRIMSON);
    mb.addTorus(0.18f, 0.020f, 16, 6,
                Mat4::translate({0.0f, 0.62f, -0.02f}) * Mat4::scale({1.0f, 0.7f, 1.15f}),
                MAT_GOLD_BRIGHT);

    // --- Graceful Smoothly Arched Neck & Golden Jingle-Bell Collar ---
    Vec3 neckBase = {0.0f, 0.66f, 0.25f};
    Vec3 neckMid  = {0.0f, 0.85f, 0.37f};
    Vec3 neckTop  = {0.0f, 1.04f, 0.43f};
    addSmoothJointLimb(mb, neckBase, neckMid, neckTop, 0.112f, 0.094f, 0.078f, 0.55f, 8, 12, MAT_DEER_BROWN);
    // Cream throat fur following the same graceful curve
    addSmoothJointLimb(mb, neckBase + Vec3{0.0f, -0.02f, 0.05f}, neckMid + Vec3{0.0f, -0.03f, 0.05f},
                       neckTop + Vec3{0.0f, -0.06f, 0.04f}, 0.075f, 0.062f, 0.048f, 0.55f, 6, 10, MAT_DEER_CREAM);
    // Festive red collar with golden jingle bells!
    Mat4 collarXf = Mat4::translate({0.0f, 0.78f, 0.31f}) * Mat4::rotateX(0.45f);
    mb.addTorus(0.115f, 0.028f, 16, 8, collarXf, MAT_CRIMSON);
    for (int b = 0; b < 6; ++b) {
        float a = b * (TWO_PI / 6.0f);
        Vec3 bp = collarXf.transformPoint({std::cos(a) * 0.135f, -0.01f, std::sin(a) * 0.135f});
        mb.addEllipsoid({0.028f, 0.028f, 0.028f}, Mat4::translate(bp), 8, 6, MAT_GOLD_BRIGHT);
    }

    // --- Sculpted Deer Head, Snout, Ears, Eyes & Nose ---
    Vec3 headPos = {0.0f, 1.08f, 0.45f};
    mb.addEllipsoid({0.095f, 0.10f, 0.13f}, Mat4::translate(headPos), 14, 10, MAT_DEER_BROWN);
    // Tapered muzzle / snout blending smoothly into rounded muzzle tip & nose
    mb.addTube(headPos + Vec3{0.0f, -0.02f, 0.06f}, headPos + Vec3{0.0f, -0.048f, 0.24f},
               0.075f, 0.048f, 12, MAT_DEER_BROWN);
    mb.addEllipsoid({0.048f, 0.042f, 0.054f}, Mat4::translate(headPos + Vec3{0.0f, -0.052f, 0.235f}), 12, 8, MAT_DEER_CREAM);

    // Nose nestled cleanly into the muzzle tip (Rudolph's iconic glowing red nose vs classic dark nose)
    if (isRudolph) {
        mb.addEllipsoid({0.035f, 0.032f, 0.036f},
                        Mat4::translate(headPos + Vec3{0.0f, -0.042f, 0.268f}), 12, 8, MAT_RUDOLPH_NOSE);
    } else {
        mb.addEllipsoid({0.028f, 0.024f, 0.028f},
                        Mat4::translate(headPos + Vec3{0.0f, -0.043f, 0.270f}), 10, 8, MAT_HOOF);
    }

    // Alert eyes & pointed ears
    for (int side = -1; side <= 1; side += 2) {
        mb.addEllipsoid({0.018f, 0.022f, 0.018f},
                        Mat4::translate(headPos + Vec3{side * 0.078f, 0.022f, 0.075f}), 8, 6, MAT_BLACK_LEATHER);
        // Pointed ear
        Mat4 earXf = Mat4::translate(headPos + Vec3{side * 0.09f, 0.085f, -0.03f})
                   * Mat4::rotateZ(-side * 0.72f)
                   * Mat4::rotateX(-0.25f);
        mb.addEllipsoid({0.028f, 0.082f, 0.036f}, earXf, 8, 6, MAT_DEER_BROWN);
    }

    // --- Majestic Seamless Branching 3D Antlers ---
    for (int side = -1; side <= 1; side += 2) {
        float s = static_cast<float>(side);
        Vec3 a0 = headPos + Vec3{s * 0.045f, 0.08f,  0.00f};
        Vec3 a1 = headPos + Vec3{s * 0.135f, 0.25f, -0.04f};
        Vec3 a2 = headPos + Vec3{s * 0.235f, 0.39f,  0.02f};
        Vec3 a3 = headPos + Vec3{s * 0.265f, 0.49f,  0.10f};

        std::vector<Vec3>  beamPts;
        std::vector<float> beamRads;
        sampleCatmullRom({a0, a1, a2, a3}, 5, 0.022f, 0.006f, beamPts, beamRads);
        mb.addSmoothTube(beamPts, beamRads, 8, MAT_ANTLER, true, true);

        // Smooth curved side tines branching organically from the main beam
        auto addTine = [&](Vec3 start, Vec3 midOff, Vec3 endOff, float r0, float r1) {
            std::vector<Vec3>  tPts;
            std::vector<float> tRads;
            sampleCatmullRom({start, start + midOff, start + endOff}, 4, r0, r1, tPts, tRads);
            mb.addSmoothTube(tPts, tRads, 7, MAT_ANTLER, true, true);
        };
        // Brow tine (sweeping forward & up)
        addTine(a1, {s * 0.015f, 0.030f, 0.065f}, {s * 0.020f, 0.085f, 0.125f}, 0.014f, 0.005f);
        // Middle upward tine
        addTine(a2, {-s * 0.015f, 0.060f, -0.025f}, {-s * 0.020f, 0.125f, -0.040f}, 0.013f, 0.005f);
        // Back fork tine
        addTine(a2, {s * 0.038f, 0.045f, -0.052f}, {s * 0.070f, 0.105f, -0.092f}, 0.012f, 0.005f);
    }

    // --- 4 Seamless Articulated Legs in a Lively Prancing / Leaping Pose ---
    // Tuck hip roots slightly inside the flank ellipsoid so legs emerge seamlessly with no flat cap edge!
    // Front Left: lifted high & bent gracefully forward (zero knee break!)
    {
        Vec3 hip  = {-0.080f, 0.61f, 0.21f};
        Vec3 knee = {-0.110f, 0.40f, 0.44f};
        Vec3 hoof = {-0.110f, 0.24f, 0.33f};
        addSmoothJointLimb(mb, hip, knee, hoof, 0.050f, 0.035f, 0.026f, 0.34f, 7, 10, MAT_DEER_BROWN, false, true);
        mb.addCylinder(0.032f, 0.027f, hoof.y - 0.05f, hoof.y + 0.015f, 10,
                       Mat4::translate({hoof.x, 0.0f, hoof.z}), MAT_HOOF);
    }
    // Front Right: reaching forward & down
    {
        Vec3 hip  = { 0.080f, 0.61f, 0.21f};
        Vec3 knee = { 0.110f, 0.34f, 0.36f};
        Vec3 hoof = { 0.110f, 0.12f, 0.44f};
        addSmoothJointLimb(mb, hip, knee, hoof, 0.050f, 0.035f, 0.026f, 0.34f, 7, 10, MAT_DEER_BROWN, false, true);
        mb.addCylinder(0.032f, 0.027f, hoof.y - 0.05f, hoof.y + 0.015f, 10,
                       Mat4::translate({hoof.x, 0.0f, hoof.z}), MAT_HOOF);
    }
    // Back Left: pushing back gracefully
    {
        Vec3 hip  = {-0.082f, 0.62f, -0.21f};
        Vec3 knee = {-0.110f, 0.36f, -0.37f};
        Vec3 hoof = {-0.110f, 0.12f, -0.48f};
        addSmoothJointLimb(mb, hip, knee, hoof, 0.054f, 0.035f, 0.026f, 0.34f, 7, 10, MAT_DEER_BROWN, false, true);
        mb.addCylinder(0.032f, 0.027f, hoof.y - 0.05f, hoof.y + 0.015f, 10,
                       Mat4::translate({hoof.x, 0.0f, hoof.z}), MAT_HOOF);
    }
    // Back Right: poised slightly forward
    {
        Vec3 hip  = { 0.082f, 0.62f, -0.21f};
        Vec3 knee = { 0.110f, 0.35f, -0.31f};
        Vec3 hoof = { 0.110f, 0.10f, -0.22f};
        addSmoothJointLimb(mb, hip, knee, hoof, 0.054f, 0.035f, 0.026f, 0.34f, 7, 10, MAT_DEER_BROWN, false, true);
        mb.addCylinder(0.032f, 0.027f, hoof.y - 0.05f, hoof.y + 0.015f, 10,
                       Mat4::translate({hoof.x, 0.0f, hoof.z}), MAT_HOOF);
    }

    return mb.data;
}

// ============================================================================
//  4. INTRICATE 3D CRYSTALLINE SNOWFLAKES (6-fold hexagonal dendritic crystals!)
//     Built with 3D diamond-beveled faceted crystal prisms so every branch
//     catches sparkling icy highlights as it tumbles close to the camera!
// ============================================================================

// Adds a 3D beveled diamond-cross-section crystal bar from p0 to p1 in the XY plane
// with half-width w0->w1 and 3D thickness (front/back ridge height) z0->z1.
void addCrystalBar(MeshBuilder& mb, Vec2 p0, Vec2 p1,
                   float w0, float w1, float z0, float z1,
                   const Material& m, bool pointedTip = true) {
    Vec2 d = p1 - p0;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 1e-5f) return;
    Vec2 dir = {d.x / len, d.y / len};
    Vec2 perp = {-dir.y, dir.x};

    Vec3 f0 = {p0.x, p0.y,  z0};
    Vec3 b0 = {p0.x, p0.y, -z0};
    Vec3 l0 = {p0.x + perp.x * w0, p0.y + perp.y * w0, 0.0f};
    Vec3 r0 = {p0.x - perp.x * w0, p0.y - perp.y * w0, 0.0f};

    Vec3 f1 = {p1.x, p1.y,  z1};
    Vec3 b1 = {p1.x, p1.y, -z1};
    Vec3 l1 = {p1.x + perp.x * w1, p1.y + perp.y * w1, 0.0f};
    Vec3 r1 = {p1.x - perp.x * w1, p1.y - perp.y * w1, 0.0f};

    // 4 beveled crystal facets along the length (outward winding)
    mb.addFlatQuad(f0, r0, r1, f1, m); // front-right
    mb.addFlatQuad(l0, f0, f1, l1, m); // front-left
    mb.addFlatQuad(r0, b0, b1, r1, m); // back-right
    mb.addFlatQuad(b0, l0, l1, b1, m); // back-left

    // Pointed faceted crystal tip
    if (pointedTip) {
        float tipLen = w1 * 1.9f;
        Vec3 tip = {p1.x + dir.x * tipLen, p1.y + dir.y * tipLen, 0.0f};
        mb.addFlatTri(f1, r1, tip, MAT_SNOW_TIP);
        mb.addFlatTri(l1, f1, tip, MAT_SNOW_TIP);
        mb.addFlatTri(r1, b1, tip, MAT_SNOW_TIP);
        mb.addFlatTri(b1, l1, tip, MAT_SNOW_TIP);
    } else {
        mb.addFlatTri(f1, r1, l1, m);
        mb.addFlatTri(b1, l1, r1, m);
    }

    // Cap start face cleanly
    mb.addFlatTri(f0, l0, r0, m);
    mb.addFlatTri(b0, r0, l0, m);
}

// Adds a 3D beveled hexagonal ice plate centered at origin
void addHexPlate(MeshBuilder& mb, float radius, float thickness, float angleOffset, const Material& m) {
    Vec3 frontC = {0.0f, 0.0f,  thickness};
    Vec3 backC  = {0.0f, 0.0f, -thickness};
    for (int i = 0; i < 6; ++i) {
        float a0 = angleOffset + i * (TWO_PI / 6.0f);
        float a1 = angleOffset + (i + 1) * (TWO_PI / 6.0f);
        Vec3 p0 = {std::cos(a0) * radius, std::sin(a0) * radius, 0.0f};
        Vec3 p1 = {std::cos(a1) * radius, std::sin(a1) * radius, 0.0f};
        mb.addFlatTri(frontC, p0, p1, m);
        mb.addFlatTri(backC,  p1, p0, m);
    }
}

// Helper to rotate a 2D vector by angle
inline Vec2 rot2(Vec2 v, float a) {
    float c = std::cos(a), s = std::sin(a);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

MeshData buildSnowflake(int variant) {
    MeshBuilder mb;

    if (variant == 0) {
        // --- Variant 0: Classic Stellar Dendrite (Iconic close-up snowflake!) ---
        addHexPlate(mb, 0.24f, 0.075f, 0.0f, MAT_SNOW_CORE);
        addHexPlate(mb, 0.14f, 0.105f, PI / 6.0f, MAT_SNOW_TIP);

        for (int arm = 0; arm < 6; ++arm) {
            float a = arm * (TWO_PI / 6.0f);
            auto R = [&](Vec2 p) { return rot2(p, a); };

            // Main crystal spine
            addCrystalBar(mb, R({0.14f, 0.0f}), R({0.94f, 0.0f}), 0.048f, 0.026f, 0.052f, 0.028f, MAT_SNOW_CORE, true);

            // 3 tiers of symmetrical 60-degree dendritic side branches
            const float pos[3] = {0.36f, 0.58f, 0.77f};
            const float len[3] = {0.34f, 0.27f, 0.16f};
            const float wid[3] = {0.032f, 0.026f, 0.020f};
            for (int t = 0; t < 3; ++t) {
                for (int s = -1; s <= 1; s += 2) {
                    Vec2 start = {pos[t], 0.0f};
                    Vec2 dir60 = {0.5f, s * 0.8660254f};
                    Vec2 end   = start + dir60 * len[t];
                    addCrystalBar(mb, R(start), R(end), wid[t], wid[t] * 0.55f, 0.036f, 0.018f, MAT_SNOW_TIP, true);

                    // Secondary tiny crystal twigs on the longest tier!
                    if (t == 0) {
                        Vec2 mid = start + dir60 * (len[t] * 0.55f);
                        Vec2 twigEnd = mid + Vec2{1.0f, 0.0f} * 0.11f;
                        addCrystalBar(mb, R(mid), R(twigEnd), 0.016f, 0.010f, 0.020f, 0.012f, MAT_SNOW_TIP, true);
                    }
                }
            }
        }
    } else if (variant == 1) {
        // --- Variant 1: Royal Fernlike Star with Hollow Hexagonal Ring ---
        addHexPlate(mb, 0.16f, 0.085f, 0.0f, MAT_SNOW_TIP);

        for (int arm = 0; arm < 6; ++arm) {
            float a = arm * (TWO_PI / 6.0f);
            float aNext = (arm + 1) * (TWO_PI / 6.0f);
            auto R = [&](Vec2 p) { return rot2(p, a); };

            // Inner hollow hexagonal crystal ring connecting arms at r = 0.34
            Vec2 r0 = rot2({0.34f, 0.0f}, a);
            Vec2 r1 = rot2({0.34f, 0.0f}, aNext);
            addCrystalBar(mb, r0, r1, 0.030f, 0.030f, 0.038f, 0.038f, MAT_SNOW_CORE, false);

            // Broad faceted arm spine
            addCrystalBar(mb, R({0.10f, 0.0f}), R({0.96f, 0.0f}), 0.044f, 0.022f, 0.050f, 0.024f, MAT_SNOW_CORE, true);

            // 4 delicate feathery pairs of fern branches
            const float pos[4] = {0.42f, 0.56f, 0.70f, 0.83f};
            const float len[4] = {0.26f, 0.30f, 0.21f, 0.12f};
            for (int t = 0; t < 4; ++t) {
                for (int s = -1; s <= 1; s += 2) {
                    Vec2 start = {pos[t], 0.0f};
                    Vec2 end   = start + Vec2{0.5f, s * 0.8660254f} * len[t];
                    addCrystalBar(mb, R(start), R(end), 0.024f, 0.013f, 0.028f, 0.015f, MAT_SNOW_TIP, true);
                }
            }
        }
    } else if (variant == 2) {
        // --- Variant 2: Layered Hexagonal Ice Plate & Starburst ---
        addHexPlate(mb, 0.44f, 0.060f, 0.0f, MAT_SNOW_CORE);
        addHexPlate(mb, 0.28f, 0.095f, PI / 6.0f, MAT_SNOW_TIP);

        for (int arm = 0; arm < 6; ++arm) {
            float a = arm * (TWO_PI / 6.0f);
            auto R = [&](Vec2 p) { return rot2(p, a); };

            // Outer faceted crystal rays
            addCrystalBar(mb, R({0.36f, 0.0f}), R({0.95f, 0.0f}), 0.055f, 0.024f, 0.048f, 0.022f, MAT_SNOW_TIP, true);

            // Broad diamond-chevron plates along each ray
            for (int s = -1; s <= 1; s += 2) {
                Vec2 pA = {0.54f, 0.0f};
                Vec2 pB = pA + Vec2{0.5f, s * 0.8660254f} * 0.26f;
                addCrystalBar(mb, R(pA), R(pB), 0.036f, 0.018f, 0.034f, 0.018f, MAT_SNOW_CORE, true);

                Vec2 pC = {0.74f, 0.0f};
                Vec2 pD = pC + Vec2{0.5f, s * 0.8660254f} * 0.16f;
                addCrystalBar(mb, R(pC), R(pD), 0.024f, 0.012f, 0.024f, 0.014f, MAT_SNOW_TIP, true);
            }
        }
    } else {
        // --- Variant 3: Crowned Forked Ice Star ---
        addHexPlate(mb, 0.20f, 0.080f, 0.0f, MAT_SNOW_CORE);

        for (int arm = 0; arm < 6; ++arm) {
            float a = arm * (TWO_PI / 6.0f);
            auto R = [&](Vec2 p) { return rot2(p, a); };

            // Slender elegant crystal shaft
            addCrystalBar(mb, R({0.14f, 0.0f}), R({0.88f, 0.0f}), 0.038f, 0.026f, 0.046f, 0.028f, MAT_SNOW_CORE, true);

            // Mid-arm diamond crystal node
            Vec2 mid = {0.48f, 0.0f};
            for (int s = -1; s <= 1; s += 2) {
                addCrystalBar(mb, R({0.34f, 0.0f}), R(mid + Vec2{0.0f, s * 0.17f}), 0.026f, 0.020f, 0.030f, 0.022f, MAT_SNOW_TIP, false);
                addCrystalBar(mb, R(mid + Vec2{0.0f, s * 0.17f}), R({0.62f, 0.0f}), 0.020f, 0.024f, 0.022f, 0.028f, MAT_SNOW_TIP, false);

                // Dramatic Y-forked crown prongs near tip
                Vec2 forkStart = {0.72f, 0.0f};
                Vec2 forkEnd   = forkStart + Vec2{0.5f, s * 0.8660254f} * 0.24f;
                addCrystalBar(mb, R(forkStart), R(forkEnd), 0.026f, 0.014f, 0.030f, 0.016f, MAT_SNOW_TIP, true);
            }
        }
    }

    return mb.data;
}

// ============================================================================
//  1b. TWINKLING 3D GOLDEN BETHLEHEM STAR FINIAL & SPARKLE GLINT FLARES
// ============================================================================
MeshData buildCarouselStar() {
    MeshBuilder mb;
    // Clean, classic 5-point 3D beveled golden Christmas star finial
    addGoldenStar3D(mb, {0.0f, 0.0f, 0.0f}, 0.34f, 0.135f, 0.105f, 5);
    return mb.data;
}

MeshData buildStarSparkle() {
    // 3-axis elongated crystalline diamond glint (looks like a gleaming 3D star twinkle!)
    MeshBuilder mb;
    const Material matSpark = {{1.00f, 0.96f, 0.78f}, 0.40f, 0.08f, 1.65f};
    auto addSpikePair = [&](Vec3 axis, Vec3 u, Vec3 v, float len, float w) {
        Vec3 tipPos = axis * len;
        Vec3 tipNeg = -axis * len;
        Vec3 p0 =  u * w;
        Vec3 p1 =  v * w;
        Vec3 p2 = -u * w;
        Vec3 p3 = -v * w;
        mb.addFlatTri(p0, p1, tipPos, matSpark);
        mb.addFlatTri(p1, p2, tipPos, matSpark);
        mb.addFlatTri(p2, p3, tipPos, matSpark);
        mb.addFlatTri(p3, p0, tipPos, matSpark);
        mb.addFlatTri(p1, p0, tipNeg, matSpark);
        mb.addFlatTri(p2, p1, tipNeg, matSpark);
        mb.addFlatTri(p3, p2, tipNeg, matSpark);
        mb.addFlatTri(p0, p3, tipNeg, matSpark);
    };
    addSpikePair({0, 1, 0}, {1, 0, 0}, {0, 0, 1}, 1.00f, 0.11f);
    addSpikePair({1, 0, 0}, {0, 0, 1}, {0, 1, 0}, 0.85f, 0.10f);
    addSpikePair({0, 0, 1}, {1, 0, 0}, {0, 1, 0}, 0.85f, 0.10f);
    return mb.data;
}

// ============================================================================
//  5. COZY NORDIC VILLAGE SQUARE, SNOW-LADEN FIR TREES & WOODEN HOUSES
// ============================================================================

void addStreetLantern(MeshBuilder& mb, Vec3 basePos) {
    Mat4 root = Mat4::translate(basePos);
    // Cast-iron decorative base & fluted post
    mb.addCylinder(0.11f, 0.075f, 0.00f, 0.26f, 10, root, MAT_IRON_DARK);
    mb.addCylinder(0.042f, 0.030f, 0.24f, 1.92f, 10, root, MAT_IRON_DARK);
    mb.addTorus(0.068f, 0.020f, 12, 6, root * Mat4::translate({0.0f, 0.26f, 0.0f}), MAT_IRON_DARK);
    mb.addTorus(0.052f, 0.016f, 12, 6, root * Mat4::translate({0.0f, 1.88f, 0.0f}), MAT_IRON_DARK);
    // Crossbar
    mb.addBox({0.14f, 0.016f, 0.016f}, root * Mat4::translate({0.0f, 1.72f, 0.0f}), MAT_IRON_DARK);
    // Lantern glass housing (rich warm amber-gold candlelight!)
    mb.addCylinder(0.075f, 0.115f, 1.92f, 2.22f, 6, root, MAT_LANTERN_GLOW);
    // Iron cap + delicate snow tuft on top of lantern
    mb.addCylinder(0.145f, 0.020f, 2.22f, 2.34f, 6, root, MAT_IRON_DARK);
    mb.addCylinder(0.125f, 0.015f, 2.27f, 2.36f, 6, root, MAT_SNOW_ROOF);
    mb.addEllipsoid({0.026f, 0.026f, 0.026f}, root * Mat4::translate({0.0f, 2.38f, 0.0f}), 8, 6, MAT_IRON_DARK);
}

void addSnowyBench(MeshBuilder& mb, Vec3 pos, float yaw, bool snowOnSeat = true) {
    Mat4 xf = Mat4::translate(pos) * Mat4::rotateY(yaw);
    // Iron legs
    for (int side = -1; side <= 1; side += 2) {
        float lx = side * 0.46f;
        mb.addBox({0.03f, 0.16f, 0.19f}, xf * Mat4::translate({lx, 0.16f, 0.0f}), MAT_IRON_DARK);
        mb.addBox({0.028f, 0.22f, 0.028f},
                  xf * Mat4::translate({lx, 0.46f, -0.17f}) * Mat4::rotateX(-0.16f), MAT_IRON_DARK);
    }
    // Wooden seat planks + backrest planks (generous width for 2 seated adults!)
    mb.addBox({0.62f, 0.028f, 0.19f}, xf * Mat4::translate({0.0f, 0.33f, 0.02f}), MAT_WOOD_WARM);
    mb.addBox({0.62f, 0.12f, 0.026f},
              xf * Mat4::translate({0.0f, 0.54f, -0.17f}) * Mat4::rotateX(-0.16f), MAT_WOOD_WARM);
    // Light dusting of snow on backrest (and on seat only when unoccupied)
    if (snowOnSeat) {
        mb.addBox({0.56f, 0.016f, 0.14f}, xf * Mat4::translate({0.0f, 0.365f, 0.02f}), MAT_SNOW_ROOF);
    }
    mb.addBox({0.58f, 0.018f, 0.032f}, xf * Mat4::translate({0.0f, 0.675f, -0.19f}), MAT_SNOW_ROOF);
}

MeshData buildVillageSquare() {
    MeshBuilder mb;

    // 1. Cobblestone Circular Town Square (local y = 0 sits flush under carousel plinth!)
    //    Base dark mortar disc
    mb.addCylinder(4.85f, 4.85f, -0.18f, -0.015f, 48, Mat4::identity(), MAT_COBBLE_A);
    //    Concentric patterned cobblestone rings with alternating warm/cool stone slabs
    struct CobbleRing { float rIn, rOut; int count; };
    const CobbleRing rings[] = {
        {2.65f, 3.18f, 24},
        {3.22f, 3.75f, 30},
        {3.79f, 4.30f, 36},
        {4.34f, 4.74f, 42},
    };
    for (int ri = 0; ri < 4; ++ri) {
        float rMid = 0.5f * (rings[ri].rIn + rings[ri].rOut);
        float halfR = 0.46f * (rings[ri].rOut - rings[ri].rIn);
        int n = rings[ri].count;
        float arcHalf = (TWO_PI * rMid / static_cast<float>(n)) * 0.44f;
        for (int k = 0; k < n; ++k) {
            float a = (static_cast<float>(k) + (ri % 2) * 0.5f) * (TWO_PI / static_cast<float>(n));
            const Material& cm = ((k + ri) % 2 == 0) ? MAT_COBBLE_B : MAT_COBBLE_A;
            float hVar = ((k * 7 + ri * 3) % 3 == 0) ? 0.008f : 0.0f;
            Mat4 xf = Mat4::rotateY(-a) * Mat4::translate({rMid, -0.006f + hVar, 0.0f});
            mb.addBox({halfR, 0.016f, arcHalf}, xf, cm);
        }
    }

    //    Raised granite curb border framing the cobblestone square
    constexpr int CURB_SEGS = 48;
    for (int i = 0; i < CURB_SEGS; ++i) {
        float a = i * (TWO_PI / CURB_SEGS);
        Mat4 xf = Mat4::rotateY(-a) * Mat4::translate({4.86f, 0.025f, 0.0f});
        mb.addBox({0.13f, 0.055f, 0.31f}, xf, (i % 2 == 0) ? MAT_STONE_CURB : MAT_COBBLE_B);
    }
    //    Subtle snowdrifts nestled along the outer plaza curb
    for (int i = 0; i < 16; ++i) {
        float a = i * (TWO_PI / 16.0f) + 0.18f;
        float rad = 5.06f + 0.14f * std::sin(i * 2.3f);
        float sx = 0.65f + 0.25f * std::sin(i * 3.1f);
        mb.addEllipsoid({sx, 0.095f, 0.42f},
                        Mat4::translate({std::cos(a) * rad, 0.01f, std::sin(a) * rad}) * Mat4::rotateY(-a),
                        10, 6, MAT_SNOW_GROUND);
    }

    // 2. Four Festive Cast-Iron Street Lanterns around the plaza perimeter
    //    (Right-side gap framed cleanly for the Hot Cocoa & Gingerbread stall!)
    const float lanternAnglesDeg[4] = {-142.0f, -44.0f, 16.0f, 170.0f};
    for (float deg : lanternAnglesDeg) {
        float a = deg * PI / 180.0f;
        addStreetLantern(mb, {std::cos(a) * 4.74f, 0.02f, std::sin(a) * 4.74f});
    }

    // 3. Two Cozy Wooden Benches facing the carousel:
    //    - Front-right bench (occupied by two seated villagers drinking steaming hot cocoa!)
    //    - Back-left snow-dusted bench for cozy plaza balance
    {
        float aR = 30.0f * PI / 180.0f;
        float bx = std::cos(aR) * 4.20f;
        float bz = std::sin(aR) * 4.20f;
        // Open 3/4 angle so both seated cocoa drinkers are clearly visible side-by-side
        float yawR = std::atan2(-bx * 0.72f, 2.20f - bz);
        addSnowyBench(mb, {bx, 0.0f, bz}, yawR, false);

        float aL = -132.0f * PI / 180.0f;
        float lx = std::cos(aL) * 4.26f;
        float lz = std::sin(aL) * 4.26f;
        float yawL = std::atan2(-lx, -lz);
        addSnowyBench(mb, {lx, 0.0f, lz}, yawL, true);
    }

    // 4. Surrounding Gently Undulating Snow-Covered Winter Ground (r = 4.9 .. 26.0)
    constexpr int R_RINGS = 20;
    constexpr int A_SEGS  = 56;
    const int stride = A_SEGS + 1;
    uint32_t base = static_cast<uint32_t>(mb.data.vertices.size());

    for (int rIdx = 0; rIdx <= R_RINGS; ++rIdx) {
        float f = static_cast<float>(rIdx) / R_RINGS;
        // Denser rings near plaza edge, wider out toward horizon
        float rad = 4.88f + (26.0f - 4.88f) * (f * f * 0.55f + f * 0.45f);
        for (int aIdx = 0; aIdx <= A_SEGS; ++aIdx) {
            float a = static_cast<float>(aIdx) / A_SEGS * TWO_PI;
            float x = std::cos(a) * rad;
            float z = std::sin(a) * rad;
            float y = getVillageGroundY(x, z);
            // Smooth analytical finite-difference normal
            const float eps = 0.25f;
            float dydx = (getVillageGroundY(x + eps, z) - getVillageGroundY(x - eps, z)) / (2.0f * eps);
            float dydz = (getVillageGroundY(x, z + eps) - getVillageGroundY(x, z - eps)) / (2.0f * eps);
            Vec3 n = normalize({-dydx, 1.0f, -dydz});
            mb.addVertex({x, y, z}, n, MAT_SNOW_GROUND);
        }
    }
    for (int rIdx = 0; rIdx < R_RINGS; ++rIdx) {
        for (int aIdx = 0; aIdx < A_SEGS; ++aIdx) {
            uint32_t i00 = base + rIdx * stride + aIdx;
            uint32_t i01 = i00 + 1;
            uint32_t i10 = i00 + stride;
            uint32_t i11 = i10 + 1;
            mb.addTri(i00, i01, i11);
            mb.addTri(i00, i11, i10);
        }
    }

    return mb.data;
}

// Helper: Organic scalloped/star-skirted Nordic spruce bough tier (looks like real drooping fir branches!)
void addSpruceBoughTier(MeshBuilder& mb, float y0, float y1, float rOuter, int lobes,
                        float angleOffset, const Material& mat, float droop = 0.08f) {
    const int total = lobes * 2;
    Vec3 apex = {0.0f, y1, 0.0f};
    Vec3 baseCenter = {0.0f, y0 + droop * 0.6f, 0.0f};
    for (int i = 0; i < total; ++i) {
        int next = (i + 1) % total;
        float a0 = angleOffset + static_cast<float>(i) / total * TWO_PI;
        float a1 = angleOffset + static_cast<float>(next) / total * TWO_PI;
        float r0 = (i % 2 == 0) ? rOuter : (rOuter * 0.68f);
        float r1 = (next % 2 == 0) ? rOuter : (rOuter * 0.68f);
        float dy0 = (i % 2 == 0) ? -droop : 0.03f;
        float dy1 = (next % 2 == 0) ? -droop : 0.03f;
        Vec3 p0 = {std::cos(a0) * r0, y0 + dy0, std::sin(a0) * r0};
        Vec3 p1 = {std::cos(a1) * r1, y0 + dy1, std::sin(a1) * r1};
        // Outward-facing upper bough slope
        mb.addFlatTri(apex, p1, p0, mat);
        // Underside skirt
        mb.addFlatTri(baseCenter, p0, p1, MAT_FIR_DARK);
    }
}

MeshData buildPineTree() {
    MeshBuilder mb;
    // Sturdy bark trunk rooted below y=0 so it sits cleanly on any snow slope
    mb.addCylinder(0.18f, 0.09f, -0.25f, 1.35f, 10, Mat4::identity(), MAT_WOOD_DARK);

    // 5 lush overlapping sculpted Nordic fir bough tiers with subtle snow dusting on upper tips!
    struct FirTier { float y0, y1, r; int lobes; };
    const FirTier tiers[5] = {
        {0.58f, 1.56f, 1.04f, 9},
        {1.14f, 2.08f, 0.86f, 8},
        {1.66f, 2.54f, 0.68f, 8},
        {2.14f, 2.94f, 0.49f, 7},
        {2.58f, 3.34f, 0.30f, 6},
    };
    for (int t = 0; t < 5; ++t) {
        const Material& pm = (t % 2 == 0) ? MAT_FIR_DARK : MAT_FIR_MID;
        float ang = t * 0.57f;
        addSpruceBoughTier(mb, tiers[t].y0, tiers[t].y1, tiers[t].r, tiers[t].lobes, ang, pm, 0.09f - t * 0.01f);

        // Delicate snow-dusted patches resting naturally on the upper boughs (not zebra stripes!)
        float snowY0 = tiers[t].y0 + (tiers[t].y1 - tiers[t].y0) * 0.46f;
        float snowR  = tiers[t].r * 0.60f;
        addSpruceBoughTier(mb, snowY0, tiers[t].y1 + 0.03f, snowR, tiers[t].lobes, ang, MAT_SNOW_ROOF, 0.03f);
    }
    return mb.data;
}

void addFramedWindow(MeshBuilder& mb, const Mat4& xf, float halfW, float halfH) {
    // Warm glowing glass pane
    mb.addBox({halfW, halfH, 0.025f}, xf, MAT_WINDOW_GLOW);
    // Dark wooden outer frame & cross mullions
    float bar = 0.026f;
    mb.addBox({halfW + bar, bar, 0.042f}, xf * Mat4::translate({0.0f,  halfH, 0.01f}), MAT_WOOD_DARK);
    mb.addBox({halfW + bar, bar, 0.042f}, xf * Mat4::translate({0.0f, -halfH, 0.01f}), MAT_WOOD_DARK);
    mb.addBox({bar, halfH + bar, 0.042f}, xf * Mat4::translate({ halfW, 0.0f, 0.01f}), MAT_WOOD_DARK);
    mb.addBox({bar, halfH + bar, 0.042f}, xf * Mat4::translate({-halfW, 0.0f, 0.01f}), MAT_WOOD_DARK);
    mb.addBox({bar * 0.72f, halfH, 0.038f}, xf * Mat4::translate({0.0f, 0.0f, 0.012f}), MAT_WOOD_DARK);
    mb.addBox({halfW, bar * 0.72f, 0.038f}, xf * Mat4::translate({0.0f, 0.0f, 0.012f}), MAT_WOOD_DARK);
    // Little snowy windowsill ledge
    mb.addBox({halfW + 0.04f, 0.022f, 0.065f}, xf * Mat4::translate({0.0f, -halfH - 0.015f, 0.035f}), MAT_SNOW_ROOF);
}

MeshData buildWoodenHouse(bool isRedCottage) {
    MeshBuilder mb;
    // Local space: front facade faces +Z, base sits at y = 0 (stone plinth extends down to -0.26)
    const float hx    = isRedCottage ? 1.05f : 1.25f;
    const float hz    = isRedCottage ? 1.20f : 0.98f;
    const float wallH = isRedCottage ? 1.52f : 1.42f;
    const float ridgeH= isRedCottage ? 1.18f : 1.05f;
    const Material& wallMat = isRedCottage ? MAT_WOOD_FALU : MAT_WOOD_WARM;
    const Material& trimMat = isRedCottage ? MAT_FUR_WHITE : MAT_WOOD_DARK;

    // Subtle per-plank wood shade & roughness variation in the exact same house color
    auto varyWood = [](const Material& base, uint32_t seed) -> Material {
        uint32_t h = seed * 2654435761u;
        h ^= h >> 16;
        float f1 = static_cast<float>(h & 0xFFu) / 255.0f;         // 0..1
        float f2 = static_cast<float>((h >> 8) & 0xFFu) / 255.0f;  // 0..1
        float mul = 0.85f + f1 * 0.28f; // subtle natural wood board variation (0.85..1.13)
        Material m = base;
        m.color = {
            std::clamp(base.color.x * mul, 0.0f, 1.0f),
            std::clamp(base.color.y * mul * (0.97f + 0.06f * f2), 0.0f, 1.0f),
            std::clamp(base.color.z * mul * (0.96f + 0.08f * f2), 0.0f, 1.0f)
        };
        m.roughness = std::clamp(base.roughness + (f2 - 0.5f) * 0.14f, 0.45f, 0.90f);
        return m;
    };

    // Dark recessed shadow-groove backing (same hue, much darker so plank seams read crisply!)
    Material grooveMat = wallMat;
    grooveMat.color    = wallMat.color * 0.34f;
    grooveMat.roughness = 0.88f;

    // 1. Stone foundation plinth anchored deeply into the snowy slope
    mb.addBox({hx + 0.07f, 0.24f, hz + 0.07f}, Mat4::translate({0.0f, -0.02f, 0.0f}), MAT_STONE_CURB);

    // 2. Recessed inner core + gable backing behind the 3D wooden planks
    float yBase = 0.20f;
    float eaveY = yBase + wallH;
    float peakY = eaveY + ridgeH;
    mb.addBox({hx - 0.012f, wallH * 0.5f, hz - 0.012f},
              Mat4::translate({0.0f, yBase + wallH * 0.5f, 0.0f}), grooveMat);
    mb.addFlatTri({-(hx - 0.01f), eaveY,  (hz - 0.01f)},
                  { (hx - 0.01f), eaveY,  (hz - 0.01f)},
                  {0.0f,          peakY,  (hz - 0.01f)}, grooveMat);
    mb.addFlatTri({ (hx - 0.01f), eaveY, -(hz - 0.01f)},
                  {-(hx - 0.01f), eaveY, -(hz - 0.01f)},
                  {0.0f,          peakY, -(hz - 0.01f)}, grooveMat);

    // 2b. Authentic 3D Beveled Nordic Clapboard Wood Planks (Klinkbeklædning) on all 4 walls!
    auto addPlankStrip = [&](const Mat4& wallXf, float x0, float x1, float y0, float y1,
                             float zIn, float zOut, const Material& mat) {
        // Tapered clapboard board: thicker/protruding along bottom (y0, zOut), tucked along top (y1, zIn)
        Vec3 bl = wallXf.transformPoint({x0, y0, zOut});
        Vec3 br = wallXf.transformPoint({x1, y0, zOut});
        Vec3 tr = wallXf.transformPoint({x1, y1, zIn});
        Vec3 tl = wallXf.transformPoint({x0, y1, zIn});
        Vec3 blB = wallXf.transformPoint({x0, y0, 0.0f});
        Vec3 brB = wallXf.transformPoint({x1, y0, 0.0f});
        Vec3 tlB = wallXf.transformPoint({x0, y1, 0.0f});
        Vec3 trB = wallXf.transformPoint({x1, y1, 0.0f});
        // Outward face (+Z in wall local space)
        mb.addFlatQuad(bl, br, tr, tl, mat);
        // Bottom lap overhang shadow lip (-Y)
        mb.addFlatQuad(blB, brB, br, bl, grooveMat);
        // Subtle top bevel edge (+Y)
        mb.addFlatQuad(tl, tr, trB, tlB, mat);
    };

    auto addClapboardWall = [&](const Mat4& wallXf, float halfW, int rows, uint32_t wallSeed) {
        float rowH = wallH / static_cast<float>(rows);
        float gapY = 0.010f; // crisp narrow dark groove between planks
        float gapX = 0.012f; // subtle staggered vertical butt-joint between boards
        for (int r = 0; r < rows; ++r) {
            float y0 = yBase + r * rowH + gapY * 0.5f;
            float y1 = yBase + (r + 1) * rowH - gapY * 0.5f;
            // Alternate 2 vs 3 staggered wooden boards per row
            int splits = (r % 2 == 0) ? 2 : 3;
            float offset = (r % 3 == 0) ? -0.18f : ((r % 3 == 1) ? 0.22f : 0.0f);
            float prevX = -halfW;
            for (int b = 0; b < splits; ++b) {
                float nextX;
                if (b == splits - 1) {
                    nextX = halfW;
                } else {
                    float frac = static_cast<float>(b + 1) / static_cast<float>(splits);
                    nextX = -halfW + frac * (2.0f * halfW) + offset * 0.45f;
                    nextX = std::clamp(nextX, prevX + 0.35f, halfW - 0.35f);
                }
                float bx0 = (b == 0) ? prevX : (prevX + gapX * 0.5f);
                float bx1 = (b == splits - 1) ? nextX : (nextX - gapX * 0.5f);
                Material pm = varyWood(wallMat, wallSeed * 97u + static_cast<uint32_t>(r * 13 + b * 7));
                addPlankStrip(wallXf, bx0, bx1, y0, y1, 0.008f, 0.026f, pm);
                prevX = nextX;
            }
        }
    };

    const int wallRows = isRedCottage ? 10 : 9;
    uint32_t houseSeed = isRedCottage ? 41u : 17u;
    addClapboardWall(Mat4::translate({0.0f, 0.0f,  hz - 0.008f}),                          hx, wallRows, houseSeed + 1);
    addClapboardWall(Mat4::translate({0.0f, 0.0f, -hz + 0.008f}) * Mat4::rotateY(PI),      hx, wallRows, houseSeed + 2);
    addClapboardWall(Mat4::translate({ hx - 0.008f, 0.0f, 0.0f}) * Mat4::rotateY(HALF_PI), hz, wallRows, houseSeed + 3);
    addClapboardWall(Mat4::translate({-hx + 0.008f, 0.0f, 0.0f}) * Mat4::rotateY(-HALF_PI),hz, wallRows, houseSeed + 4);

    // 2c. Tapered 3D Clapboard Wood Planks stepping cleanly up both gables!
    auto addClapboardGable = [&](const Mat4& wallXf, int rows, uint32_t gableSeed) {
        float rowH = ridgeH / static_cast<float>(rows);
        float gapY = 0.010f;
        for (int r = 0; r < rows; ++r) {
            float y0 = eaveY + r * rowH + gapY * 0.5f;
            float y1 = eaveY + (r + 1) * rowH - gapY * 0.5f;
            float wBot = hx * std::max(0.0f, 1.0f - (y0 - eaveY) / ridgeH);
            float wTop = hx * std::max(0.0f, 1.0f - (y1 - eaveY) / ridgeH);
            if (wBot < 0.04f) continue;

            Material pm = varyWood(wallMat, gableSeed * 83u + static_cast<uint32_t>(r * 19));
            float zIn = 0.008f, zOut = 0.025f;
            Vec3 bl = wallXf.transformPoint({-wBot, y0, zOut});
            Vec3 br = wallXf.transformPoint({ wBot, y0, zOut});
            Vec3 tr = wallXf.transformPoint({ wTop, y1, zIn});
            Vec3 tl = wallXf.transformPoint({-wTop, y1, zIn});
            Vec3 blB = wallXf.transformPoint({-wBot, y0, 0.0f});
            Vec3 brB = wallXf.transformPoint({ wBot, y0, 0.0f});
            mb.addFlatQuad(bl, br, tr, tl, pm);
            mb.addFlatQuad(blB, brB, br, bl, grooveMat);
        }
    };
    const int gableRows = isRedCottage ? 8 : 7;
    addClapboardGable(Mat4::translate({0.0f, 0.0f,  hz - 0.008f}),                     gableRows, houseSeed + 10);
    addClapboardGable(Mat4::translate({0.0f, 0.0f, -hz + 0.008f}) * Mat4::rotateY(PI), gableRows, houseSeed + 11);

    // Corner timber posts & horizontal eaves trim beams framing the plank ends cleanly
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            mb.addBox({0.068f, wallH * 0.52f, 0.068f},
                      Mat4::translate({sx * (hx + 0.015f), yBase + wallH * 0.5f, sz * (hz + 0.015f)}),
                      trimMat);
        }
    }
    mb.addBox({hx + 0.06f, 0.045f, 0.048f}, Mat4::translate({0.0f, eaveY,  hz + 0.025f}), trimMat);
    mb.addBox({hx + 0.06f, 0.045f, 0.048f}, Mat4::translate({0.0f, eaveY, -hz - 0.025f}), trimMat);

    // 3. Seamless Mitered Pitched Wooden Roof & Thick Snow Blanket (zero ridge overlap or notch!)
    auto addExtrudedChevron = [&](Vec2 bL, Vec2 bM, Vec2 bR, Vec2 tL, Vec2 tM, Vec2 tR,
                                  float z0, float z1, const Material& mat) {
        auto P = [](Vec2 p, float z) -> Vec3 { return {p.x, p.y, z}; };
        // Front (+z1) gable chevron face (CCW outward +Z)
        mb.addFlatQuad(P(bL, z1), P(bM, z1), P(tM, z1), P(tL, z1), mat);
        mb.addFlatQuad(P(bM, z1), P(bR, z1), P(tR, z1), P(tM, z1), mat);
        // Back (+z0) gable chevron face (CCW outward -Z)
        mb.addFlatQuad(P(bM, z0), P(bL, z0), P(tL, z0), P(tM, z0), mat);
        mb.addFlatQuad(P(bR, z0), P(bM, z0), P(tM, z0), P(tR, z0), mat);
        // Top slopes (outward up-left & up-right)
        mb.addFlatQuad(P(tL, z1), P(tM, z1), P(tM, z0), P(tL, z0), mat);
        mb.addFlatQuad(P(tM, z1), P(tR, z1), P(tR, z0), P(tM, z0), mat);
        // Underside soffits (outward down-left & down-right)
        mb.addFlatQuad(P(bM, z1), P(bL, z1), P(bL, z0), P(bM, z0), mat);
        mb.addFlatQuad(P(bR, z1), P(bM, z1), P(bM, z0), P(bR, z0), mat);
        // Left & right eave fascia end-faces
        mb.addFlatQuad(P(bL, z0), P(bL, z1), P(tL, z1), P(tL, z0), mat);
        mb.addFlatQuad(P(bR, z1), P(bR, z0), P(tR, z0), P(tR, z1), mat);
    };

    float overX = 0.28f;
    float overZ = 0.24f;
    float slope = std::atan2(ridgeH, hx);
    float cs    = std::cos(slope);
    float sn    = std::sin(slope);
    float runX  = hx + overX;
    float dropY = runX * (ridgeH / hx);

    // Exact mitered dark wooden roof deck
    float tWood  = 0.085f;
    float dyWood = tWood / cs;
    Vec2 wBotL = {-runX, peakY - dropY};
    Vec2 wBotM = { 0.0f, peakY};
    Vec2 wBotR = { runX, peakY - dropY};
    Vec2 wTopL = {wBotL.x - sn * tWood, wBotL.y + cs * tWood};
    Vec2 wTopM = {0.0f,                 peakY + dyWood};
    Vec2 wTopR = {wBotR.x + sn * tWood, wBotR.y + cs * tWood};
    addExtrudedChevron(wBotL, wBotM, wBotR, wTopL, wTopM, wTopR, -(hz + overZ), hz + overZ, MAT_WOOD_DARK);

    // Exact mitered thick cozy snow blanket resting seamlessly atop the wooden roof!
    float tSnow  = 0.125f;
    float dySnow = tSnow / cs;
    float sOver  = 0.025f;
    Vec2 sBotL = {wTopL.x - cs * sOver, wTopL.y - sn * sOver};
    Vec2 sBotM = wTopM;
    Vec2 sBotR = {wTopR.x + cs * sOver, wTopR.y - sn * sOver};
    Vec2 sTopL = {sBotL.x - sn * tSnow, sBotL.y + cs * tSnow};
    Vec2 sTopM = {0.0f,                 wTopM.y + dySnow};
    Vec2 sTopR = {sBotR.x + sn * tSnow, sBotR.y + cs * tSnow};
    addExtrudedChevron(sBotL, sBotM, sBotR, sTopL, sTopM, sTopR, -(hz + overZ + 0.02f), hz + overZ + 0.02f, MAT_SNOW_ROOF);

    // 4. Rustic Stone Chimney with snow rim (slightly taller on brown chalet for clear smoke plume!)
    float chimX = isRedCottage ? -hx * 0.48f : hx * 0.45f;
    float chimZ = -hz * 0.28f;
    float chimTop = peakY + (isRedCottage ? 0.34f : 0.42f);
    mb.addBox({0.18f, 0.50f, 0.18f}, Mat4::translate({chimX, chimTop - 0.50f, chimZ}), MAT_STONE_CURB);
    mb.addBox({0.22f, 0.045f, 0.22f}, Mat4::translate({chimX, chimTop, chimZ}), MAT_SNOW_ROOF);

    // 5. Handcrafted Vertical-Plank Wooden Front Door + Tiny Snowy Porch Overhang + Glowing Windows
    float doorX = isRedCottage ? 0.0f : -0.42f;
    float doorZ = hz + 0.024f;
    // Outer wooden doorframe
    mb.addBox({0.275f, 0.50f, 0.028f}, Mat4::translate({doorX, yBase + 0.49f, doorZ - 0.008f}), MAT_WOOD_DARK);
    // 5 vertical dark-timber door planks with subtle tone variation
    for (int dp = 0; dp < 5; ++dp) {
        float px = doorX - 0.20f + dp * 0.10f;
        Material dMat = varyWood(MAT_WOOD_DARK, houseSeed * 53u + static_cast<uint32_t>(dp * 11));
        mb.addBox({0.044f, 0.465f, 0.028f}, Mat4::translate({px, yBase + 0.48f, doorZ + 0.006f}), dMat);
    }
    // Two rustic horizontal timber cross-battens & brass doorknob
    mb.addBox({0.23f, 0.028f, 0.016f}, Mat4::translate({doorX, yBase + 0.24f, doorZ + 0.032f}), MAT_WOOD_DARK);
    mb.addBox({0.23f, 0.028f, 0.016f}, Mat4::translate({doorX, yBase + 0.74f, doorZ + 0.032f}), MAT_WOOD_DARK);
    mb.addEllipsoid({0.028f, 0.028f, 0.028f}, Mat4::translate({doorX + 0.15f, 0.68f, doorZ + 0.045f}), 8, 6, MAT_GOLD_BRIGHT);

    // Small porch canopy above door with snow
    mb.addBox({0.36f, 0.03f, 0.22f},
              Mat4::translate({doorX, 1.24f, hz + 0.20f}) * Mat4::rotateX(0.24f), MAT_WOOD_DARK);
    mb.addBox({0.37f, 0.04f, 0.23f},
              Mat4::translate({doorX, 1.29f, hz + 0.20f}) * Mat4::rotateX(0.24f), MAT_SNOW_ROOF);

    // Warm glowing front windows sitting flush on top of the clapboard planks
    const float winZ = hz + 0.024f;
    if (isRedCottage) {
        addFramedWindow(mb, Mat4::translate({-0.58f, 0.96f, winZ}), 0.19f, 0.22f);
        addFramedWindow(mb, Mat4::translate({ 0.58f, 0.96f, winZ}), 0.19f, 0.22f);
        // Attic gable window
        addFramedWindow(mb, Mat4::translate({ 0.00f, eaveY + 0.44f, winZ}), 0.18f, 0.20f);
    } else {
        addFramedWindow(mb, Mat4::translate({ 0.42f, 0.96f, winZ}), 0.28f, 0.23f);
        // Attic gable window
        addFramedWindow(mb, Mat4::translate({ 0.00f, eaveY + 0.38f, winZ}), 0.20f, 0.18f);
    }

    // Warm glowing side windows (both +X and -X walls)
    const float winX = hx + 0.024f;
    addFramedWindow(mb, Mat4::translate({ winX, 0.96f,  0.22f}) * Mat4::rotateY(HALF_PI),  0.22f, 0.22f);
    addFramedWindow(mb, Mat4::translate({-winX, 0.96f,  0.22f}) * Mat4::rotateY(-HALF_PI), 0.22f, 0.22f);

    return mb.data;
}

// ============================================================================
//  6. WINTER VILLAGERS (SNOWBALL-THROWING CHILDREN, STROLLING & SEATED ADULTS),
//     SNOWBALLS & RISING CHIMNEY SMOKE
// ============================================================================
MeshData buildChild(const Material& coatMat, const Material& scarfMat, const Material& hatMat) {
    MeshBuilder mb;
    // Local space: boots rest at y = 0, facing +Z, total height ~0.78

    // Winter boots & legs
    for (int side = -1; side <= 1; side += 2) {
        float lx = side * 0.062f;
        mb.addEllipsoid({0.042f, 0.036f, 0.058f}, Mat4::translate({lx, 0.036f, 0.015f}), 8, 6, MAT_BLACK_LEATHER);
        mb.addCylinder(0.036f, 0.042f, 0.06f, 0.26f, 10, Mat4::translate({lx, 0.0f, 0.0f}), MAT_PANTS_DARK);
    }

    // Cozy flared winter parka & white fur trim hem
    mb.addCylinder(0.148f, 0.105f, 0.22f, 0.51f, 14, Mat4::identity(), coatMat);
    mb.addTorus(0.148f, 0.024f, 14, 6, Mat4::translate({0.0f, 0.23f, 0.0f}), MAT_FUR_WHITE);

    // Knitted winter scarf + dangling front scarf tail
    mb.addTorus(0.095f, 0.030f, 14, 8, Mat4::translate({0.0f, 0.515f, 0.0f}), scarfMat);
    mb.addBox({0.032f, 0.085f, 0.016f},
              Mat4::translate({-0.045f, 0.42f, 0.115f}) * Mat4::rotateZ(0.18f) * Mat4::rotateX(-0.15f),
              scarfMat);

    // Cute rosy head, eyes & nose
    Vec3 hc = {0.0f, 0.61f, 0.005f};
    mb.addEllipsoid({0.096f, 0.098f, 0.096f}, Mat4::translate(hc), 14, 10, MAT_SKIN);
    mb.addEllipsoid({0.014f, 0.015f, 0.012f}, Mat4::translate(hc + Vec3{-0.034f, 0.015f, 0.086f}), 6, 5, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.014f, 0.015f, 0.012f}, Mat4::translate(hc + Vec3{ 0.034f, 0.015f, 0.086f}), 6, 5, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.018f, 0.015f, 0.020f}, Mat4::translate(hc + Vec3{ 0.000f,-0.005f, 0.094f}), 6, 5, MAT_CHEEK);
    mb.addEllipsoid({0.022f, 0.016f, 0.012f}, Mat4::translate(hc + Vec3{-0.052f,-0.012f, 0.078f}), 6, 5, MAT_CHEEK);
    mb.addEllipsoid({0.022f, 0.016f, 0.012f}, Mat4::translate(hc + Vec3{ 0.052f,-0.012f, 0.078f}), 6, 5, MAT_CHEEK);

    // Snug knitted winter beanie + fluffy pom-pom
    mb.addTorus(0.094f, 0.026f, 14, 8, Mat4::translate(hc + Vec3{0.0f, 0.052f, -0.005f}) * Mat4::rotateX(-0.12f), MAT_FUR_WHITE);
    mb.addEllipsoid({0.092f, 0.078f, 0.092f}, Mat4::translate(hc + Vec3{0.0f, 0.078f, -0.010f}), 12, 8, hatMat);
    mb.addEllipsoid({0.036f, 0.036f, 0.036f}, Mat4::translate(hc + Vec3{0.0f, 0.165f, -0.020f}), 8, 6, MAT_FUR_WHITE);

    // Left arm extended playfully for balance (tucked deep into coat shoulder, flush cuff & mitten!)
    {
        Vec3 sh = {-0.068f, 0.455f, 0.00f};
        Vec3 el = {-0.180f, 0.390f, 0.04f};
        Vec3 ha = {-0.165f, 0.330f, 0.11f};
        addSmoothJointLimb(mb, sh, el, ha, 0.044f, 0.034f, 0.028f, 0.48f, 7, 10, coatMat, false, false);
        Vec3 dir = normalize(ha - el);
        mb.addTorus(0.028f, 0.014f, 10, 6, alignDirMat(ha, dir), MAT_FUR_WHITE);
        mb.addEllipsoid({0.032f, 0.036f, 0.032f}, alignDirMat(ha + dir * 0.026f, dir), 8, 6, scarfMat);
    }

    // Right arm raised in a lively snowball-throwing pose (tucked deep into coat shoulder, flush cuff & mitten!)
    {
        Vec3 sh = {0.068f, 0.455f, 0.00f};
        Vec3 el = {0.175f, 0.455f, 0.06f};
        Vec3 ha = {0.155f, 0.580f, 0.15f};
        addSmoothJointLimb(mb, sh, el, ha, 0.044f, 0.034f, 0.028f, 0.48f, 7, 10, coatMat, false, false);
        Vec3 dir = normalize(ha - el);
        mb.addTorus(0.028f, 0.014f, 10, 6, alignDirMat(ha, dir), MAT_FUR_WHITE);
        mb.addEllipsoid({0.033f, 0.037f, 0.033f}, alignDirMat(ha + dir * 0.026f, dir), 8, 6, scarfMat);
    }

    return mb.data;
}

// Helper: Cozy Ceramic Mug filled with rich dark Hot Cocoa & whipped cream/marshmallow!
void addCocoaMug(MeshBuilder& mb, const Mat4& xf, const Material& mugMat, float scale = 1.0f) {
    Mat4 m = xf * Mat4::scale(scale);
    // Ceramic mug body + rim
    mb.addCylinder(0.044f, 0.048f, 0.0f, 0.095f, 12, m, mugMat);
    mb.addTorus(0.047f, 0.006f, 12, 6, m * Mat4::translate({0.0f, 0.094f, 0.0f}), MAT_FUR_WHITE);
    // Curved side handle
    mb.addTorus(0.026f, 0.008f, 10, 6,
                m * Mat4::translate({0.048f, 0.048f, 0.0f}) * Mat4::rotateX(HALF_PI), mugMat);
    // Rich dark hot cocoa surface + fluffy white whipped cream / marshmallow dollop!
    mb.addCylinder(0.041f, 0.041f, 0.082f, 0.091f, 10, m, MAT_COCOA_DARK);
    mb.addEllipsoid({0.024f, 0.016f, 0.024f}, m * Mat4::translate({0.005f, 0.098f, 0.003f}), 8, 6, MAT_FUR_WHITE);
    mb.addEllipsoid({0.014f, 0.012f, 0.014f}, m * Mat4::translate({-0.014f, 0.096f, -0.006f}), 7, 5, MAT_FUR_WHITE);
}

// Helper: Cute 3D Sculpted Gingerbread Man cookie with white icing buttons!
void addGingerbreadMan(MeshBuilder& mb, const Mat4& xf, float scale = 1.0f) {
    Mat4 m = xf * Mat4::scale(scale);
    // Head & torso
    mb.addEllipsoid({0.036f, 0.038f, 0.014f}, m * Mat4::translate({0.0f, 0.092f, 0.0f}), 10, 8, MAT_GINGERBREAD);
    mb.addEllipsoid({0.038f, 0.048f, 0.014f}, m * Mat4::translate({0.0f, 0.028f, 0.0f}), 10, 8, MAT_GINGERBREAD);
    // Outstretched little arms & legs
    mb.addEllipsoid({0.042f, 0.015f, 0.012f}, m * Mat4::translate({-0.048f, 0.052f, 0.0f}) * Mat4::rotateZ(0.25f), 8, 6, MAT_GINGERBREAD);
    mb.addEllipsoid({0.042f, 0.015f, 0.012f}, m * Mat4::translate({ 0.048f, 0.052f, 0.0f}) * Mat4::rotateZ(-0.25f), 8, 6, MAT_GINGERBREAD);
    mb.addEllipsoid({0.017f, 0.040f, 0.012f}, m * Mat4::translate({-0.024f,-0.032f, 0.0f}) * Mat4::rotateZ(-0.22f), 8, 6, MAT_GINGERBREAD);
    mb.addEllipsoid({0.017f, 0.040f, 0.012f}, m * Mat4::translate({ 0.024f,-0.032f, 0.0f}) * Mat4::rotateZ(0.22f), 8, 6, MAT_GINGERBREAD);
    // Tiny white icing eyes & festive buttons on front (+Z)
    mb.addEllipsoid({0.006f, 0.006f, 0.006f}, m * Mat4::translate({-0.012f, 0.098f, 0.014f}), 6, 5, MAT_FUR_WHITE);
    mb.addEllipsoid({0.006f, 0.006f, 0.006f}, m * Mat4::translate({ 0.012f, 0.098f, 0.014f}), 6, 5, MAT_FUR_WHITE);
    mb.addEllipsoid({0.007f, 0.007f, 0.006f}, m * Mat4::translate({ 0.000f, 0.044f, 0.015f}), 6, 5, MAT_SANTA_RED);
    mb.addEllipsoid({0.007f, 0.007f, 0.006f}, m * Mat4::translate({ 0.000f, 0.020f, 0.015f}), 6, 5, MAT_FUR_WHITE);
}

MeshData buildAdult(const Material& coatMat, const Material& scarfMat, const Material& hatMat, bool seated, bool sippingMug = false) {
    MeshBuilder mb;
    // Standing: boots at y=0, total height ~1.12
    // Seated:   boots at y=0, hips rest neatly on y=0.35 wooden bench seat, facing +Z

    const float hipY = seated ? 0.36f : 0.42f;
    const float torsoZ = seated ? -0.02f : 0.0f;

    if (!seated) {
        // Standing boots & trousers
        for (int side = -1; side <= 1; side += 2) {
            float lx = side * 0.072f;
            mb.addEllipsoid({0.048f, 0.040f, 0.072f}, Mat4::translate({lx, 0.040f, 0.020f}), 8, 6, MAT_BLACK_LEATHER);
            mb.addCylinder(0.042f, 0.048f, 0.07f, 0.44f, 10, Mat4::translate({lx, 0.0f, 0.0f}), MAT_PANTS_DARK);
        }
        // Long tailored winter wool coat
        mb.addCylinder(0.185f, 0.132f, 0.30f, 0.80f, 16, Mat4::identity(), coatMat);
        mb.addTorus(0.158f, 0.022f, 16, 6, Mat4::translate({0.0f, 0.54f, 0.0f}), MAT_BLACK_LEATHER);
    } else {
        // Relaxed seated bent legs resting cleanly on the bench & cobblestones!
        for (int side = -1; side <= 1; side += 2) {
            float lx = side * 0.078f;
            Vec3 hip   = {lx, 0.40f, -0.03f};
            Vec3 knee  = {lx, 0.38f,  0.22f};
            Vec3 ankle = {lx, 0.07f,  0.25f};
            addSmoothJointLimb(mb, hip, knee, ankle, 0.056f, 0.048f, 0.042f, 0.38f, 7, 10, MAT_PANTS_DARK, false, false);
            mb.addEllipsoid({0.048f, 0.040f, 0.075f}, Mat4::translate({lx, 0.040f, 0.275f}), 8, 6, MAT_BLACK_LEATHER);
        }
        // Cozy winter coat torso resting on seat
        mb.addCylinder(0.168f, 0.130f, 0.35f, 0.78f, 16, Mat4::translate({0.0f, 0.0f, torsoZ}), coatMat);
        // Lap skirt draping over thighs
        mb.addEllipsoid({0.165f, 0.070f, 0.145f}, Mat4::translate({0.0f, 0.40f, 0.08f}), 12, 8, coatMat);
    }

    const float shoulderY = seated ? 0.77f : 0.80f;
    // Cozy warm scarf around neck + front drape
    mb.addTorus(0.108f, 0.034f, 14, 8, Mat4::translate({0.0f, shoulderY + 0.01f, torsoZ}), scarfMat);
    mb.addBox({0.038f, 0.12f, 0.018f},
              Mat4::translate({0.048f, shoulderY - 0.11f, torsoZ + 0.135f}) * Mat4::rotateZ(-0.10f),
              scarfMat);

    // Head, rosy cheeks & winter hat
    Vec3 hc = {0.0f, shoulderY + 0.125f, torsoZ + 0.008f};
    mb.addEllipsoid({0.102f, 0.110f, 0.102f}, Mat4::translate(hc), 14, 10, MAT_SKIN);
    mb.addEllipsoid({0.013f, 0.015f, 0.012f}, Mat4::translate(hc + Vec3{-0.036f, 0.016f, 0.092f}), 6, 5, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.013f, 0.015f, 0.012f}, Mat4::translate(hc + Vec3{ 0.036f, 0.016f, 0.092f}), 6, 5, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.018f, 0.015f, 0.022f}, Mat4::translate(hc + Vec3{ 0.000f,-0.005f, 0.102f}), 6, 5, MAT_CHEEK);
    mb.addEllipsoid({0.022f, 0.016f, 0.012f}, Mat4::translate(hc + Vec3{-0.056f,-0.012f, 0.082f}), 6, 5, MAT_CHEEK);
    mb.addEllipsoid({0.022f, 0.016f, 0.012f}, Mat4::translate(hc + Vec3{ 0.056f,-0.012f, 0.082f}), 6, 5, MAT_CHEEK);

    // Cozy winter beanie / brimmed hat
    mb.addTorus(0.102f, 0.026f, 14, 8, Mat4::translate(hc + Vec3{0.0f, 0.060f, -0.005f}), hatMat);
    mb.addEllipsoid({0.098f, 0.082f, 0.098f}, Mat4::translate(hc + Vec3{0.0f, 0.085f, -0.008f}), 12, 8, hatMat);
    mb.addEllipsoid({0.032f, 0.032f, 0.032f}, Mat4::translate(hc + Vec3{0.0f, 0.175f, -0.015f}), 8, 6, MAT_FUR_WHITE);

    // Smooth bent winter coat arms tucked deeply into coat shoulders with flush cuffs & mittens!
    if (!seated) {
        for (int side = -1; side <= 1; side += 2) {
            float s = static_cast<float>(side);
            Vec3 sh = {s * 0.082f, shoulderY - 0.065f, 0.00f};
            Vec3 el = {s * 0.195f, shoulderY - 0.220f, 0.03f};
            Vec3 ha = {s * 0.155f, shoulderY - 0.340f, 0.12f};
            addSmoothJointLimb(mb, sh, el, ha, 0.050f, 0.039f, 0.032f, 0.48f, 7, 10, coatMat, false, false);
            Vec3 dir = normalize(ha - el);
            mb.addTorus(0.032f, 0.015f, 10, 6, alignDirMat(ha, dir), coatMat);
            mb.addEllipsoid({0.035f, 0.040f, 0.035f}, alignDirMat(ha + dir * 0.028f, dir), 8, 6, MAT_BLACK_LEATHER);
        }
    } else {
        // Seated villagers drinking piping hot cocoa from cozy ceramic mugs!
        // Right arm raised holding the hot cocoa mug up toward chest/mouth; left arm warming beside it
        const Material& mugMat = sippingMug ? MAT_SANTA_RED : MAT_MUG_CREAM;
        Vec3 mugPos = sippingMug ? Vec3{0.02f, shoulderY + 0.005f, 0.175f}
                                 : Vec3{0.00f, shoulderY - 0.075f, 0.195f};

        // Right arm holding mug handle
        {
            Vec3 sh = {0.082f, shoulderY - 0.065f, torsoZ};
            Vec3 el = {0.190f, shoulderY - 0.165f, torsoZ + 0.095f};
            Vec3 ha = {mugPos.x + 0.068f, mugPos.y + 0.035f, mugPos.z - 0.015f};
            addSmoothJointLimb(mb, sh, el, ha, 0.050f, 0.039f, 0.031f, 0.48f, 7, 10, coatMat, false, false);
            Vec3 dir = normalize(ha - el);
            mb.addTorus(0.031f, 0.015f, 10, 6, alignDirMat(ha, dir), MAT_FUR_WHITE);
            mb.addEllipsoid({0.034f, 0.038f, 0.034f}, alignDirMat(ha + dir * 0.024f, dir), 8, 6, scarfMat);
        }
        // Left arm cupping the warm side of the mug (or resting warmly nearby)
        {
            Vec3 sh = {-0.082f, shoulderY - 0.065f, torsoZ};
            Vec3 el = {-0.185f, shoulderY - 0.185f, torsoZ + 0.085f};
            Vec3 ha = sippingMug ? Vec3{-0.085f, hipY + 0.135f, 0.165f}
                                 : Vec3{mugPos.x - 0.065f, mugPos.y + 0.032f, mugPos.z - 0.010f};
            addSmoothJointLimb(mb, sh, el, ha, 0.050f, 0.039f, 0.031f, 0.48f, 7, 10, coatMat, false, false);
            Vec3 dir = normalize(ha - el);
            mb.addTorus(0.031f, 0.015f, 10, 6, alignDirMat(ha, dir), MAT_FUR_WHITE);
            mb.addEllipsoid({0.034f, 0.038f, 0.034f}, alignDirMat(ha + dir * 0.024f, dir), 8, 6, scarfMat);
        }
        // Piping hot ceramic cocoa mug with whipped cream!
        Mat4 mugXf = Mat4::translate(mugPos) * Mat4::rotateX(sippingMug ? -0.18f : 0.0f);
        addCocoaMug(mb, mugXf, mugMat, 1.15f);
    }

    return mb.data;
}

MeshData buildSnowball() {
    MeshBuilder mb;
    mb.addEllipsoid({0.065f, 0.065f, 0.065f}, Mat4::identity(), 10, 8, MAT_SNOWBALL);
    return mb.data;
}

MeshData buildSmokePuff() {
    // Organic fluffy 5-lobe cloud puff cluster for realistic curling chimney smoke!
    MeshBuilder mb;
    mb.addEllipsoid({0.55f, 0.48f, 0.55f}, Mat4::translate({ 0.00f,  0.00f,  0.00f}), 10, 8, MAT_SMOKE);
    mb.addEllipsoid({0.42f, 0.38f, 0.42f}, Mat4::translate({ 0.36f,  0.14f,  0.12f}), 9,  7, MAT_SMOKE);
    mb.addEllipsoid({0.40f, 0.36f, 0.40f}, Mat4::translate({-0.34f,  0.10f, -0.14f}), 9,  7, MAT_SMOKE);
    mb.addEllipsoid({0.36f, 0.34f, 0.36f}, Mat4::translate({ 0.10f,  0.34f, -0.22f}), 8,  6, MAT_SMOKE);
    mb.addEllipsoid({0.35f, 0.32f, 0.35f}, Mat4::translate({-0.14f, -0.18f,  0.26f}), 8,  6, MAT_SMOKE);
    return mb.data;
}

MeshData buildSteamPuff() {
    // Delicate wispy bright-white steam curl rising from piping hot cocoa!
    MeshBuilder mb;
    mb.addEllipsoid({0.46f, 0.56f, 0.46f}, Mat4::translate({ 0.00f,  0.00f,  0.00f}), 9, 7, MAT_STEAM);
    mb.addEllipsoid({0.34f, 0.40f, 0.34f}, Mat4::translate({ 0.24f,  0.22f,  0.08f}), 8, 6, MAT_STEAM);
    mb.addEllipsoid({0.32f, 0.36f, 0.32f}, Mat4::translate({-0.22f, -0.16f, -0.10f}), 8, 6, MAT_STEAM);
    return mb.data;
}

// ============================================================================
//  7. COZY CHRISTMAS MARKET STALL SERVING HOT COCOA & GINGERBREAD!
//     Local space: serving counter faces +Z, base sits at y = 0
//     (All parts strictly non-overlapping so there is ZERO Z-fighting/flickering!)
// ============================================================================
MeshData buildCocoaStall() {
    MeshBuilder mb;
    const float hx = 0.80f;  // 1.60 wide
    const float hz = 0.48f;  // 0.96 deep
    const float counterY = 0.78f;
    const float roofY    = 1.72f;

    // 1. Recessed dark wooden core (cleanly inside the planks & posts — zero coplanar overlap!)
    mb.addBox({hx - 0.04f, counterY * 0.5f, hz - 0.04f},
              Mat4::translate({0.0f, counterY * 0.5f, 0.0f}), MAT_WOOD_DARK);

    // 2. Four sturdy wooden corner posts (strictly framing the outer corners)
    const float postH = 0.050f;
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            mb.addBox({postH, roofY * 0.5f, postH},
                      Mat4::translate({sx * (hx - postH), roofY * 0.5f, sz * (hz - postH)}), MAT_WOOD_DARK);
        }
    }

    // 3. Horizontal timber planks strictly fitted BETWEEN the corner posts (zero corner Z-fighting!)
    const float frontPlankHW = hx - 2.0f * postH - 0.008f;
    const float sidePlankHD  = hz - 2.0f * postH - 0.008f;
    for (int r = 0; r < 5; ++r) {
        float py = 0.085f + r * 0.145f;
        const Material& pm = (r % 2 == 0) ? MAT_WOOD_WARM : MAT_WOOD_FALU;
        // Front (+Z) & Back (-Z) planks proud of core, well clear of corner posts
        mb.addBox({frontPlankHW, 0.062f, 0.018f}, Mat4::translate({0.0f, py,  hz - 0.022f}), pm);
        mb.addBox({frontPlankHW, 0.062f, 0.018f}, Mat4::translate({0.0f, py, -hz + 0.022f}), pm);
        // Left (-X) & Right (+X) side planks proud of core, well clear of corner posts
        mb.addBox({0.018f, 0.062f, sidePlankHD},  Mat4::translate({ hx - 0.022f, py, 0.0f}), pm);
        mb.addBox({0.018f, 0.062f, sidePlankHD},  Mat4::translate({-hx + 0.022f, py, 0.0f}), pm);
    }

    // Wide overhanging serving countertop shelf sitting cleanly ON TOP of counterY
    mb.addBox({hx + 0.09f, 0.036f, hz + 0.16f}, Mat4::translate({0.0f, counterY + 0.036f, 0.06f}), MAT_WOOD_WARM);

    // Sheltered back wooden booth wall strictly BETWEEN the rear posts & above the counter
    float backH = roofY - (counterY + 0.08f);
    mb.addBox({frontPlankHW, backH * 0.5f, 0.028f},
              Mat4::translate({0.0f, counterY + 0.08f + backH * 0.5f, -hz + 0.045f}), MAT_WOOD_WARM);

    // Upper front header beam cleanly bridging between front posts
    mb.addBox({frontPlankHW, 0.042f, 0.042f}, Mat4::translate({0.0f, roofY - 0.042f, hz - postH}), MAT_WOOD_DARK);

    // 4. Festive Red-and-Cream Striped Sloped Awning Roof + Thick Snow Cap (ZERO overlapping faces!)
    constexpr int STRIPES = 7;
    float roofW = (hx + 0.18f) * 2.0f;
    float sw    = roofW / STRIPES;
    Mat4 roofTilt = Mat4::translate({0.0f, roofY + 0.15f, 0.05f}) * Mat4::rotateX(0.22f);
    for (int i = 0; i < STRIPES; ++i) {
        float sx = -roofW * 0.5f + (i + 0.5f) * sw;
        const Material& sm = (i % 2 == 0) ? MAT_CRIMSON : MAT_MUG_CREAM;
        // Exact non-overlapping half-width (sw * 0.498f) prevents any coplanar Z-fighting!
        mb.addBox({sw * 0.498f, 0.036f, hz + 0.30f}, roofTilt * Mat4::translate({sx, 0.0f, 0.0f}), sm);
        // Scalloped hanging valance flaps strictly below front overhang
        mb.addEllipsoid({sw * 0.46f, 0.075f, 0.024f},
                        Mat4::translate({sx, roofY - 0.04f, hz + 0.28f}), 8, 6, sm);
    }
    // Cozy snowy blanket resting cleanly ABOVE the roof stripes (bottom at +0.040 > roof top +0.036!)
    mb.addBox({hx + 0.20f, 0.050f, hz + 0.31f}, roofTilt * Mat4::translate({0.0f, 0.090f, 0.0f}), MAT_SNOW_ROOF);

    // 5. Pine Garland + Warm Glowing Fairy Bulbs + Hanging Amber Lantern!
    for (int g = 0; g < 9; ++g) {
        float gx = -hx + 0.10f + g * ((2.0f * hx - 0.20f) / 8.0f);
        float sag = -0.045f * std::sin(static_cast<float>(g) / 8.0f * PI);
        mb.addEllipsoid({0.10f, 0.060f, 0.050f}, Mat4::translate({gx, roofY - 0.105f + sag, hz + 0.055f}), 8, 6, MAT_FIR_MID);
        if (g % 2 == 0) {
            mb.addEllipsoid({0.028f, 0.028f, 0.028f},
                            Mat4::translate({gx, roofY - 0.135f + sag, hz + 0.105f}), 7, 5, MAT_LANTERN_GLOW);
        } else {
            mb.addEllipsoid({0.024f, 0.024f, 0.024f},
                            Mat4::translate({gx, roofY - 0.125f + sag, hz + 0.105f}), 7, 5, MAT_SANTA_RED);
        }
    }
    // Hanging warm amber market lamp under front-right awning
    mb.addCylinder(0.010f, 0.010f, roofY - 0.24f, roofY - 0.02f, 6, Mat4::translate({0.52f, 0.0f, hz + 0.12f}), MAT_IRON_DARK);
    mb.addCylinder(0.052f, 0.070f, roofY - 0.39f, roofY - 0.24f, 6, Mat4::translate({0.52f, 0.0f, hz + 0.12f}), MAT_LANTERN_GLOW);
    mb.addCylinder(0.090f, 0.015f, roofY - 0.24f, roofY - 0.17f, 6, Mat4::translate({0.52f, 0.0f, hz + 0.12f}), MAT_IRON_DARK);

    // 6. Charming Wooden Sign Board on Front Roof Peak (strictly layered in Z — zero flickering!)
    Vec3 signC = {0.0f, roofY + 0.34f, hz + 0.18f};
    mb.addBox({0.46f, 0.17f, 0.026f}, Mat4::translate(signC), MAT_WOOD_DARK);                         // z: -0.026..+0.026
    mb.addBox({0.41f, 0.13f, 0.014f}, Mat4::translate(signC + Vec3{0.0f, 0.0f, 0.042f}), MAT_MUG_CREAM); // z: +0.028..+0.056
    // Cute 3D cocoa mug icon & 3D gingerbread man icon cleanly proud of sign face (+0.056)
    addCocoaMug(mb, Mat4::translate(signC + Vec3{-0.17f, -0.065f, 0.115f}), MAT_SANTA_RED, 1.30f);
    addGingerbreadMan(mb, Mat4::translate(signC + Vec3{0.17f, -0.025f, 0.078f}), 1.40f);

    // 7. Serving Counter Props: Gleaming Copper Cocoa Kettle, Steaming Mugs & Gingerbread Cookies!
    const float topY = counterY + 0.074f; // Cleanly above countertop top (+0.072)

    // Gleaming copper hot-cocoa kettle/urn on left side of counter (x=-0.46, z=0.20)
    Vec3 urnPos = {-0.46f, topY, 0.20f};
    mb.addCylinder(0.115f, 0.105f, 0.00f, 0.26f, 14, Mat4::translate(urnPos), MAT_COPPER);
    mb.addEllipsoid({0.112f, 0.045f, 0.112f}, Mat4::translate(urnPos + Vec3{0.0f, 0.26f, 0.0f}), 12, 8, MAT_COPPER);
    mb.addEllipsoid({0.028f, 0.028f, 0.028f}, Mat4::translate(urnPos + Vec3{0.0f, 0.315f, 0.0f}), 8, 6, MAT_GOLD_BRIGHT);
    mb.addTorus(0.118f, 0.012f, 14, 6, Mat4::translate(urnPos + Vec3{0.0f, 0.06f, 0.0f}), MAT_GOLD_BRIGHT);
    mb.addTorus(0.112f, 0.012f, 14, 6, Mat4::translate(urnPos + Vec3{0.0f, 0.22f, 0.0f}), MAT_GOLD_BRIGHT);
    // Brass dispenser spout
    mb.addTube(urnPos + Vec3{0.0f, 0.09f, 0.11f}, urnPos + Vec3{0.0f, 0.07f, 0.19f}, 0.014f, 0.011f, 8, MAT_GOLD_BRIGHT);

    // 3 Cozy Ceramic Mugs of Hot Cocoa with Whipped Cream lined up on counter!
    addCocoaMug(mb, Mat4::translate({-0.16f, topY, 0.36f}) * Mat4::rotateY(0.4f),  MAT_SANTA_RED, 1.15f);
    addCocoaMug(mb, Mat4::translate({-0.01f, topY, 0.40f}) * Mat4::rotateY(-0.3f), MAT_MUG_CREAM, 1.15f);
    addCocoaMug(mb, Mat4::translate({ 0.14f, topY, 0.35f}) * Mat4::rotateY(0.8f),  MAT_COAT_GREEN, 1.15f);

    // Wooden Gingerbread Serving Tray cleanly stacked (zero overlapping bottoms!)
    Vec3 trayPos = {0.44f, topY, 0.28f};
    mb.addBox({0.24f, 0.014f, 0.17f}, Mat4::translate(trayPos + Vec3{0.0f, 0.014f, 0.0f}), MAT_WOOD_DARK);  // y: 0..0.028
    mb.addBox({0.21f, 0.008f, 0.14f}, Mat4::translate(trayPos + Vec3{0.0f, 0.038f, 0.0f}), MAT_MUG_CREAM);  // y: 0.030..0.046
    // 3 cute gingerbread men standing upright on the tray
    addGingerbreadMan(mb, Mat4::translate(trayPos + Vec3{-0.12f, 0.105f, -0.02f}) * Mat4::rotateX(-0.18f), 1.05f);
    addGingerbreadMan(mb, Mat4::translate(trayPos + Vec3{ 0.00f, 0.110f,  0.00f}) * Mat4::rotateX(-0.16f), 1.10f);
    addGingerbreadMan(mb, Mat4::translate(trayPos + Vec3{ 0.12f, 0.105f, -0.02f}) * Mat4::rotateX(-0.18f), 1.05f);
    // Gingerbread cookie rounds/stars lying cleanly ON TOP of cream doily (+0.048)
    mb.addCylinder(0.036f, 0.036f, 0.048f, 0.064f, 6, Mat4::translate(trayPos + Vec3{-0.07f, 0.0f, 0.085f}), MAT_GINGERBREAD);
    mb.addCylinder(0.036f, 0.036f, 0.048f, 0.064f, 6, Mat4::translate(trayPos + Vec3{ 0.07f, 0.0f, 0.085f}), MAT_GINGERBREAD);
    mb.addEllipsoid({0.016f, 0.008f, 0.016f}, Mat4::translate(trayPos + Vec3{-0.07f, 0.068f, 0.085f}), 7, 5, MAT_FUR_WHITE);
    mb.addEllipsoid({0.016f, 0.008f, 0.016f}, Mat4::translate(trayPos + Vec3{ 0.07f, 0.068f, 0.085f}), 7, 5, MAT_FUR_WHITE);

    // 8. Cheerful Friendly Vendor standing behind the counter serving cocoa & gingerbread!
    Vec3 vPos = {0.06f, 0.0f, -0.14f};
    // Torso (festive green winter sweater + cozy red apron cleanly proud of sweater!)
    mb.addCylinder(0.155f, 0.125f, 0.68f, 1.15f, 14, Mat4::translate(vPos), MAT_COAT_GREEN);
    mb.addBox({0.095f, 0.16f, 0.018f}, Mat4::translate(vPos + Vec3{0.0f, 0.96f, 0.165f}), MAT_SANTA_RED);
    mb.addTorus(0.108f, 0.032f, 14, 8, Mat4::translate(vPos + Vec3{0.0f, 1.16f, 0.0f}), MAT_FUR_WHITE);
    // Smiling rosy head + festive red knit cap
    Vec3 vhc = vPos + Vec3{0.0f, 1.28f, 0.01f};
    mb.addEllipsoid({0.105f, 0.112f, 0.105f}, Mat4::translate(vhc), 14, 10, MAT_SKIN);
    mb.addEllipsoid({0.014f, 0.015f, 0.012f}, Mat4::translate(vhc + Vec3{-0.036f, 0.015f, 0.094f}), 6, 5, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.014f, 0.015f, 0.012f}, Mat4::translate(vhc + Vec3{ 0.036f, 0.015f, 0.094f}), 6, 5, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.022f, 0.016f, 0.014f}, Mat4::translate(vhc + Vec3{-0.056f,-0.010f, 0.084f}), 6, 5, MAT_CHEEK);
    mb.addEllipsoid({0.022f, 0.016f, 0.014f}, Mat4::translate(vhc + Vec3{ 0.056f,-0.010f, 0.084f}), 6, 5, MAT_CHEEK);
    mb.addTorus(0.104f, 0.028f, 14, 8, Mat4::translate(vhc + Vec3{0.0f, 0.062f, -0.005f}), MAT_FUR_WHITE);
    mb.addEllipsoid({0.100f, 0.084f, 0.100f}, Mat4::translate(vhc + Vec3{0.0f, 0.090f, -0.008f}), 12, 8, MAT_SANTA_RED);
    mb.addEllipsoid({0.036f, 0.036f, 0.036f}, Mat4::translate(vhc + Vec3{0.0f, 0.180f, -0.016f}), 8, 6, MAT_FUR_WHITE);
    // Vendor's friendly arms resting cleanly on the counter (tucked deep into shoulders!)
    for (int side = -1; side <= 1; side += 2) {
        float s = static_cast<float>(side);
        Vec3 sh = vPos + Vec3{s * 0.082f, 1.10f, 0.00f};
        Vec3 el = vPos + Vec3{s * 0.200f, 0.96f, 0.10f};
        Vec3 ha = vPos + Vec3{s * 0.150f, topY + 0.045f, 0.28f};
        addSmoothJointLimb(mb, sh, el, ha, 0.048f, 0.038f, 0.031f, 0.48f, 7, 10, MAT_COAT_GREEN, false, false);
        Vec3 dir = normalize(ha - el);
        mb.addTorus(0.030f, 0.014f, 10, 6, alignDirMat(ha, dir), MAT_FUR_WHITE);
        mb.addEllipsoid({0.034f, 0.038f, 0.034f}, alignDirMat(ha + dir * 0.025f, dir), 8, 6, MAT_SKIN);
    }

    return mb.data;
}

// ============================================================================
//  8. EMIL'S DECORATED CHRISTMAS TREE & EMIL HANGING ORNAMENTS
//     (Beside the warm brown wooden house on the left of the square!)
// ============================================================================
MeshData buildEmilTree() {
    MeshBuilder mb;
    // Sturdy bark trunk rooted below y=0 so it sits cleanly on sloped snow
    mb.addCylinder(0.16f, 0.08f, -0.25f, 1.25f, 10, Mat4::identity(), MAT_WOOD_DARK);

    // 5 lush festive spruce bough tiers with delicate snow dusting on upper tips
    struct FirTier { float y0, y1, r; int lobes; };
    const FirTier tiers[5] = {
        {0.46f, 1.38f, 0.96f, 9},
        {0.96f, 1.84f, 0.79f, 8},
        {1.42f, 2.24f, 0.62f, 8},
        {1.86f, 2.58f, 0.44f, 7},
        {2.24f, 2.90f, 0.26f, 6},
    };
    for (int t = 0; t < 5; ++t) {
        const Material& pm = (t % 2 == 0) ? MAT_PINE_GREEN : MAT_FIR_MID;
        float ang = t * 0.55f;
        addSpruceBoughTier(mb, tiers[t].y0, tiers[t].y1, tiers[t].r, tiers[t].lobes, ang, pm, 0.08f - t * 0.01f);

        // Gentle snow dusting high on each bough tier
        float snowY0 = tiers[t].y0 + (tiers[t].y1 - tiers[t].y0) * 0.54f;
        float snowR  = tiers[t].r * 0.52f;
        addSpruceBoughTier(mb, snowY0, tiers[t].y1 + 0.025f, snowR, tiers[t].lobes, ang, MAT_SNOW_ROOF, 0.025f);
    }

    // Draped golden beaded garland spiraling gracefully around the lower 4 tiers
    constexpr int GARLAND_PTS = 56;
    for (int i = 0; i < GARLAND_PTS; ++i) {
        float u = static_cast<float>(i) / static_cast<float>(GARLAND_PTS - 1);
        float y = 0.64f + u * 1.84f;
        float a = u * TWO_PI * 3.25f;
        float rBase = 0.88f * (1.0f - u * 0.76f) + 0.04f;
        float swag  = -0.055f * std::fabs(std::sin(a * 3.0f));
        Vec3 gp = {std::cos(a) * rBase, y + swag, std::sin(a) * rBase};
        mb.addEllipsoid({0.026f, 0.026f, 0.026f}, Mat4::translate(gp), 7, 5, MAT_GOLD_BRIGHT);
    }

    // Colorful glossy Christmas baubles & warm glowing fairy lights tucked onto branch tips!
    const Material baubleMats[5] = {
        MAT_SANTA_RED, MAT_GOLD_BRIGHT, MAT_COAT_BLUE, MAT_SILVER, MAT_COAT_BERRY
    };
    const Material bulbMats[3] = {
        MAT_WARM_BULB, MAT_RUBY_BULB, MAT_EMERALD_BULB
    };
    for (int t = 0; t < 4; ++t) {
        int count = tiers[t].lobes;
        float ang0 = t * 0.55f;
        for (int k = 0; k < count; ++k) {
            float a = ang0 + static_cast<float>(k) / static_cast<float>(count) * TWO_PI;
            float r = tiers[t].r * 0.90f;
            float y = tiers[t].y0 + 0.05f;
            Vec3 bp = {std::cos(a) * r, y, std::sin(a) * r};
            // Hang glossy bauble below branch tip
            mb.addEllipsoid({0.052f, 0.052f, 0.052f}, Mat4::translate(bp + Vec3{0.0f, -0.048f, 0.0f}),
                            9, 7, baubleMats[(t * 3 + k) % 5]);
            mb.addCylinder(0.014f, 0.014f, -0.002f, 0.018f, 6, Mat4::translate(bp), MAT_GOLD_BRIGHT);

            // Alternating warm twinkling fairy light nestled slightly higher on the bough
            float aL = a + (PI / static_cast<float>(count));
            float rL = tiers[t].r * 0.72f;
            float yL = tiers[t].y0 + (tiers[t].y1 - tiers[t].y0) * 0.34f;
            mb.addEllipsoid({0.032f, 0.032f, 0.032f},
                            Mat4::translate({std::cos(aL) * rL, yL, std::sin(aL) * rL}),
                            7, 5, bulbMats[(t + k) % 3]);
        }
    }

    // Festive little 5-point golden star finial atop Emil's tree
    addGoldenStar3D(mb, {0.0f, 3.00f, 0.0f}, 0.17f, 0.068f, 0.048f, 5);

    // Small open wooden crate of spare Christmas ornaments resting in the snow near the base (+X, +Z side)
    Vec3 boxC = {0.72f, 0.11f, 0.56f};
    Mat4 boxXf = Mat4::translate(boxC) * Mat4::rotateY(0.35f);
    mb.addBox({0.17f, 0.02f, 0.13f}, boxXf * Mat4::translate({0.0f, -0.09f, 0.0f}), MAT_WOOD_WARM);
    mb.addBox({0.17f, 0.10f, 0.018f}, boxXf * Mat4::translate({0.0f, 0.0f,  0.112f}), MAT_WOOD_WARM);
    mb.addBox({0.17f, 0.10f, 0.018f}, boxXf * Mat4::translate({0.0f, 0.0f, -0.112f}), MAT_WOOD_WARM);
    mb.addBox({0.018f, 0.10f, 0.094f}, boxXf * Mat4::translate({ 0.152f, 0.0f, 0.0f}), MAT_WOOD_DARK);
    mb.addBox({0.018f, 0.10f, 0.094f}, boxXf * Mat4::translate({-0.152f, 0.0f, 0.0f}), MAT_WOOD_DARK);
    // Gleaming spare ornaments peeking out of the crate
    mb.addEllipsoid({0.046f, 0.046f, 0.046f}, boxXf * Mat4::translate({-0.06f, 0.09f, -0.02f}), 8, 6, MAT_SANTA_RED);
    mb.addEllipsoid({0.044f, 0.044f, 0.044f}, boxXf * Mat4::translate({ 0.05f, 0.10f,  0.03f}), 8, 6, MAT_GOLD_BRIGHT);
    mb.addEllipsoid({0.042f, 0.042f, 0.042f}, boxXf * Mat4::translate({ 0.01f, 0.08f, -0.05f}), 8, 6, MAT_COAT_BLUE);

    return mb.data;
}

MeshData buildEmilDecorating() {
    MeshBuilder mb;
    // Local space: step-stool base rests at y = 0 (legs extend down to -0.10 for snowy slope),
    // Emil stands on stool top (y = 0.16), facing +Z (toward the tree!), reaching up to hang a bauble!

    // 1. Sturdy rustic wooden step-stool so Emil can reach the middle boughs cleanly!
    const float stoolY = 0.16f;
    mb.addBox({0.20f, 0.022f, 0.16f}, Mat4::translate({0.0f, stoolY - 0.022f, 0.0f}), MAT_WOOD_WARM);
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            mb.addBox({0.024f, 0.12f, 0.024f},
                      Mat4::translate({sx * 0.155f, 0.02f, sz * 0.115f}), MAT_WOOD_DARK);
        }
    }

    // 2. Emil's winter boots & warm trousers standing firmly on the step-stool
    for (int side = -1; side <= 1; side += 2) {
        float lx = side * 0.066f;
        mb.addEllipsoid({0.045f, 0.038f, 0.064f}, Mat4::translate({lx, stoolY + 0.038f, 0.018f}), 8, 6, MAT_BLACK_LEATHER);
        mb.addCylinder(0.038f, 0.045f, stoolY + 0.06f, stoolY + 0.28f, 10, Mat4::translate({lx, 0.0f, 0.0f}), MAT_PANTS_DARK);
    }

    // 3. Cozy bright Nordic crimson winter coat with white fur hem & golden knit scarf!
    mb.addCylinder(0.158f, 0.114f, stoolY + 0.24f, stoolY + 0.55f, 14, Mat4::identity(), MAT_SANTA_RED);
    mb.addTorus(0.158f, 0.025f, 14, 6, Mat4::translate({0.0f, stoolY + 0.25f, 0.0f}), MAT_FUR_WHITE);
    mb.addTorus(0.102f, 0.032f, 14, 8, Mat4::translate({0.0f, stoolY + 0.555f, 0.0f}), MAT_SCARF_GOLD);
    mb.addBox({0.035f, 0.095f, 0.018f},
              Mat4::translate({-0.052f, stoolY + 0.45f, 0.122f}) * Mat4::rotateZ(0.18f) * Mat4::rotateX(-0.15f),
              MAT_SCARF_GOLD);

    // 4. Rosy head tilted cheerfully upward toward the branch he's decorating, wearing a cobalt-blue beanie!
    Vec3 hc = {0.0f, stoolY + 0.655f, 0.012f};
    Mat4 headXf = Mat4::translate(hc) * Mat4::rotateX(-0.24f);
    mb.addEllipsoid({0.102f, 0.105f, 0.102f}, headXf, 14, 10, MAT_SKIN);
    mb.addEllipsoid({0.014f, 0.016f, 0.012f}, headXf * Mat4::translate({-0.036f, 0.016f, 0.092f}), 6, 5, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.014f, 0.016f, 0.012f}, headXf * Mat4::translate({ 0.036f, 0.016f, 0.092f}), 6, 5, MAT_BLACK_LEATHER);
    mb.addEllipsoid({0.018f, 0.015f, 0.020f}, headXf * Mat4::translate({ 0.000f,-0.004f, 0.100f}), 6, 5, MAT_CHEEK);
    mb.addEllipsoid({0.023f, 0.016f, 0.012f}, headXf * Mat4::translate({-0.055f,-0.012f, 0.082f}), 6, 5, MAT_CHEEK);
    mb.addEllipsoid({0.023f, 0.016f, 0.012f}, headXf * Mat4::translate({ 0.055f,-0.012f, 0.082f}), 6, 5, MAT_CHEEK);
    // Snug blue knitted winter hat + white fur cuff & fluffy pom-pom
    mb.addTorus(0.100f, 0.027f, 14, 8, headXf * Mat4::translate({0.0f, 0.056f, -0.006f}) * Mat4::rotateX(-0.12f), MAT_FUR_WHITE);
    mb.addEllipsoid({0.098f, 0.082f, 0.098f}, headXf * Mat4::translate({0.0f, 0.082f, -0.010f}), 12, 8, MAT_COAT_BLUE);
    mb.addEllipsoid({0.038f, 0.038f, 0.038f}, headXf * Mat4::translate({0.0f, 0.174f, -0.022f}), 8, 6, MAT_FUR_WHITE);

    // 5. Right arm reaching high up & forward toward the Christmas tree bough holding a gleaming golden bauble!
    {
        Vec3 sh = {0.072f, stoolY + 0.495f, 0.00f};
        Vec3 el = {0.165f, stoolY + 0.595f, 0.12f};
        Vec3 ha = {0.095f, stoolY + 0.775f, 0.255f};
        addSmoothJointLimb(mb, sh, el, ha, 0.046f, 0.036f, 0.030f, 0.48f, 7, 10, MAT_SANTA_RED, false, false);
        Vec3 dir = normalize(ha - el);
        mb.addTorus(0.030f, 0.015f, 10, 6, alignDirMat(ha, dir), MAT_FUR_WHITE);
        Vec3 mitPos = ha + dir * 0.026f;
        mb.addEllipsoid({0.034f, 0.038f, 0.034f}, alignDirMat(mitPos, dir), 8, 6, MAT_SCARF_GOLD);

        // Gleaming Christmas bauble hanging from Emil's raised hand onto the tree branch!
        Vec3 baublePos = mitPos + Vec3{0.0f, -0.052f, 0.042f};
        mb.addCylinder(0.014f, 0.014f, 0.042f, 0.062f, 6, Mat4::translate(baublePos), MAT_GOLD_BRIGHT);
        mb.addEllipsoid({0.054f, 0.054f, 0.054f}, Mat4::translate(baublePos), 10, 8, MAT_GOLD_STAR);
    }

    // 6. Left arm raised partway forward holding a spare ruby bauble ready to hang!
    {
        Vec3 sh = {-0.072f, stoolY + 0.495f, 0.00f};
        Vec3 el = {-0.175f, stoolY + 0.435f, 0.07f};
        Vec3 ha = {-0.135f, stoolY + 0.495f, 0.195f};
        addSmoothJointLimb(mb, sh, el, ha, 0.046f, 0.036f, 0.030f, 0.48f, 7, 10, MAT_SANTA_RED, false, false);
        Vec3 dir = normalize(ha - el);
        mb.addTorus(0.030f, 0.015f, 10, 6, alignDirMat(ha, dir), MAT_FUR_WHITE);
        Vec3 mitPos = ha + dir * 0.026f;
        mb.addEllipsoid({0.034f, 0.038f, 0.034f}, alignDirMat(mitPos, dir), 8, 6, MAT_SCARF_GOLD);
        mb.addEllipsoid({0.046f, 0.046f, 0.046f}, Mat4::translate(mitPos + Vec3{0.0f, 0.042f, 0.015f}), 9, 7, MAT_RUBY_BULB);
    }

    return mb.data;
}

} // namespace

float getVillageGroundY(float x, float z) {
    float r = std::sqrt(x * x + z * z);
    if (r <= 5.0f) return 0.0f;
    float t = std::clamp((r - 5.0f) / 13.0f, 0.0f, 1.0f);
    float s = t * t * (3.0f - 2.0f * t);
    // Gentle rise toward the back (-z) & soft natural snowdrifts
    float backSlope = std::clamp((-z + 2.0f) / 16.0f, 0.0f, 1.0f);
    float drift = 0.22f * std::sin(x * 0.34f + 0.5f) * std::cos(z * 0.28f - 0.3f)
                + 0.14f * std::sin((x + z) * 0.22f);
    return s * (0.22f + 1.30f * backSlope + drift);
}

DemoMeshes buildAllDemoMeshes() {
    DemoMeshes out;
    out.meshes[static_cast<size_t>(MeshId::CarouselBase)]    = buildCarouselBase();
    out.meshes[static_cast<size_t>(MeshId::CarouselStar)]    = buildCarouselStar();
    out.meshes[static_cast<size_t>(MeshId::StarSparkle)]     = buildStarSparkle();
    out.meshes[static_cast<size_t>(MeshId::SantaSleigh)]     = buildSantaSleigh();
    out.meshes[static_cast<size_t>(MeshId::Reindeer)]        = buildReindeer(false);
    out.meshes[static_cast<size_t>(MeshId::ReindeerRudolph)] = buildReindeer(true);
    out.meshes[static_cast<size_t>(MeshId::Snowflake0)]      = buildSnowflake(0);
    out.meshes[static_cast<size_t>(MeshId::Snowflake1)]      = buildSnowflake(1);
    out.meshes[static_cast<size_t>(MeshId::Snowflake2)]      = buildSnowflake(2);
    out.meshes[static_cast<size_t>(MeshId::Snowflake3)]      = buildSnowflake(3);
    out.meshes[static_cast<size_t>(MeshId::VillageSquare)]   = buildVillageSquare();
    out.meshes[static_cast<size_t>(MeshId::PineTree)]        = buildPineTree();
    out.meshes[static_cast<size_t>(MeshId::WoodenHouseA)]    = buildWoodenHouse(false);
    out.meshes[static_cast<size_t>(MeshId::WoodenHouseB)]    = buildWoodenHouse(true);
    out.meshes[static_cast<size_t>(MeshId::ChildBlue)]       = buildChild(MAT_COAT_BLUE,  MAT_SANTA_RED,  MAT_SANTA_RED);
    out.meshes[static_cast<size_t>(MeshId::ChildGreen)]      = buildChild(MAT_COAT_GREEN, MAT_SCARF_GOLD, MAT_COAT_BERRY);
    out.meshes[static_cast<size_t>(MeshId::ChildBerry)]      = buildChild(MAT_COAT_BERRY, MAT_FUR_WHITE,  MAT_COAT_BLUE);
    out.meshes[static_cast<size_t>(MeshId::AdultCoatA)]      = buildAdult(MAT_COAT_CAMEL, MAT_COAT_GREEN, MAT_WOOD_DARK, false);
    out.meshes[static_cast<size_t>(MeshId::AdultCoatB)]      = buildAdult(MAT_COAT_NAVY,  MAT_SANTA_RED,  MAT_COAT_NAVY, false);
    out.meshes[static_cast<size_t>(MeshId::AdultSeatedA)]    = buildAdult(MAT_COAT_TEAL,  MAT_SCARF_GOLD, MAT_COAT_TEAL, true, true);
    out.meshes[static_cast<size_t>(MeshId::AdultSeatedB)]    = buildAdult(MAT_COAT_PLUM,  MAT_FUR_WHITE,  MAT_COAT_PLUM, true, false);
    out.meshes[static_cast<size_t>(MeshId::Snowball)]        = buildSnowball();
    out.meshes[static_cast<size_t>(MeshId::SmokePuff)]       = buildSmokePuff();
    out.meshes[static_cast<size_t>(MeshId::SteamPuff)]       = buildSteamPuff();
    out.meshes[static_cast<size_t>(MeshId::CocoaStall)]      = buildCocoaStall();
    out.meshes[static_cast<size_t>(MeshId::EmilTree)]        = buildEmilTree();
    out.meshes[static_cast<size_t>(MeshId::EmilDecorating)]  = buildEmilDecorating();
    return out;
}

} // namespace xmas
