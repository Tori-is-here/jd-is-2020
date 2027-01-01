#ifndef ENGINE_FRISE_H
#define ENGINE_FRISE_H

#include "Color.h"
#include "FriseConfig.h"
#include "FriseParts.h"
#include "ObjectFactory.h"
#include "Pickable.h"
#include "Vec2Triple.h"

namespace engine {

// A strip of pictures along a line, such as the ground. The name of the class is
// known
class Frise : public Pickable {
public:
    static const u32 c_id = 0x99BA2AA8;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Pickable::IsClassId(id);
    }

    static const char* GetTypeName() NEVER_INLINE { return GetObjectName(); }
    static const char* GetObjectName();

    static void operator delete(void* p)
    {
        if (p)
            Free(p);
    }

    Frise();
    // The destructor is the compiler's own

    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return CreateObject<Frise>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual Type GetType() const { return Type_Frise; }
    virtual void Remove();
    virtual void Load(u32 mode);
    virtual void Start(bbool unk);
    virtual void Stop(bbool unk);
    virtual void Unload(bbool unk);
    virtual void Update(f32 time);
    virtual void Draw(void* unk);
    virtual void OnEvent(GameEvent* event);
    virtual void Unk60();
    virtual void Unk64();
    virtual void OnMoved(const Vec3& from) { UpdateShape(); }
    virtual void OnDepthChanged(f32 from);
    virtual void OnTurned(f32 from) { UpdateShape(); }
    virtual void OnScaleChanged(const Vec2& from) { UpdateShape(); }
    virtual void Unk84();
    virtual void LoadTemplate();
    virtual void Pause();
    virtual void Resume();

    static void Unk277F48(const Vector<Frise*>& frises);
    void Unk26F6E0();
    void Reload();
    void SetColor(const Color& color);
    void SetAlpha(f32 alpha);
    void ResetColors();
    void ResetParameters();
    void Clear();

    Color GetColor() const { return m_drawnParameters.m_color; }
    const Vector<PolyLine*>* GetLines() const { return m_collision ? &m_collision->m_lines : NULL; }

private:
    enum Mode {
        Mode_Unk0,
        Mode_Unk1,
        Mode_Unk2,
        Mode_Unk3,
        Mode_Unk4,
        Mode_Unk5
    };

    void Unk26CF04();
    FriseConfig* GetConfig() const { return reinterpret_cast<FriseConfig*>(m_template); }

    // If it isn't where its shape was made
    void CheckTransform();
    void UpdateShape();
    void MoveParts();
    void UpdateFluid(const Vec2Triple& transform);
    void UpdateColor(f32 time);
    void UpdateLastCollision();
    void UpdateCollision();
    void EnableCollision();
    void DisableCollision();
    void MoveCollision(const Vec2Triple& transform);
    void MoveLine(const Vec2Triple& transform);
    void MoveBounds(const Aabb& local, Aabb& bounds, const Vec2Triple& transform) const;
    void UpdateColliders();
    void AddLine(const FriseConfig* config);
    void RemoveLine();
    // Makes the meshes and the collision lines. If it is being loaded, the
    // graphics objects are made later
    void Build(bbool isLoading);
    void StartBuild(FriseConfig* config, s32 textureCount, bbool isLoading);
    void SetUpBuilder(FriseConfig* config);
    void MakeLine(FriseConfig* config);
    // The first texture of the line itself, or -1
    s32 FindTexture(const FriseConfig* config) const;
    void GetTransform(Matrix44& transform) const;
    void CreateCollision();
    void CreateCollision(u32 count);
    void CreateLines(u32 count);
    void SetUpLine(PolyLine* line);
    void CreateCollider(PolyLine* line) NEVER_INLINE;
    void UpdateBounds(const Vec2Triple& transform);
    void ConnectLines();
    void MoveMeshes(const Vec2Triple& transform);
    void Unk294890(const f32& unk);
    void Unk26E194();
    void DrawParts(void* views);
    void LoadShader();
    void UnloadShader();
    void Unk26FBA0(bbool unk);
    void FinishBuild();
    void DestroyCollision();
    void DestroyFluid();
    void CreateFluid();
    void Unk290CC0();
    void Unk293E74();
    void Unk293FD4();
    void Unk294A5C();
    void Unk294ACC();
    void Unk290D30();
    void Unk294068();
    void Unk286A10();
    void Unk2903B8(const FriseConfig* config);
    void Unk290F98();
    void Unk294D10();
    void Unk27D388(FriseEdges& a, FriseEdgeRuns& b);
    void Unk28E770(FriseEdges& a, FriseEdgeRuns& b);
    void Unk29B804(FriseEdgeRuns& b);
    void Unk284100(FriseEdges& a, FriseEdgeRuns& b, FriseCollisionRuns& c);
    void Unk28846C(FriseEdges& a, FriseEdgeRuns& b);
    void Unk2838A4(FriseEdges& a, FriseEdgeRuns& b, f32 unk);
    void Unk284210(FriseEdges& a, FriseEdgeRuns& b);
    void Unk27E454(FriseEdges& a, FriseEdgeRuns& b);
    void Unk27FE98(FriseEdges& a, FriseEdgeRuns& b, FriseCollisionRuns& c);
    void Unk2811F0(FriseEdges& a, FriseEdgeRuns& b);
    void Unk2849C4(FriseEdges& a, FriseEdgeRuns& b);
    void Unk286620(FriseEdges& a, FriseEdgeRuns& b, FriseCollisionRuns& c);
    void Unk2849C0(FriseEdges& a, FriseEdgeRuns& b);
    void Unk286568(FriseEdges& a, FriseEdgeRuns& b, FriseCollisionRuns& c);
    void Unk2887F8(FriseEdges& a, FriseEdgeRuns& b);
    void Unk28A208(FriseEdges& a, FriseEdgeRuns& b, FriseCollisionRuns& c);
    void Unk2819F8(FriseEdges& edges, FriseEdgeRuns& runs, u32& unk);
    void Unk28783C(FriseEdges& a, FriseEdgeRuns& b);
    void Unk299C4C(FriseEdges& a);
    void Unk28BBAC(FriseEdges& a, FriseEdgeRuns& b);
    void Unk28D350(FriseEdges& a, FriseEdgeRuns& b, FriseCollisionRuns& c);

    void CloseLines();
    bbool IsOnLine(const Vec2& position, const Vec2& x, const Vec2& origin, f32 distance) const;
    bbool MoveLastPoint(const FriseConfig* config, PointList& line, const Vec2& position, Vec2& last, const Vec2& secondLast, const u32& count, Path& material) const;
    bbool AddPoint(const FriseConfig* config, PointList& line, const Vec2& position, Vec2& last, Vec2& secondLast, u32& count, Path& material) const;
    void AddPointWithMaterial(const FriseConfig* config, PointList& line, const Vec2& position, Vec2& last, Vec2& secondLast, u32& count, Path& material) const;
    void SetFirstMaterial(const FriseCollisionRun& run, PointList& line) const;
    void SetLastMaterial(const FriseCollisionRun& run, PointList& line) const;
    void FillLine(const FriseConfig* config, FrisePoints& points, FriseMaterialRanges& ranges, const FriseCollisionRun& run);

    // Shorter edges than this are left out, if they don't have to be there
    f32 GetShortLength(const FriseConfig* config) const;
    f32 GetShortBendLength(const FriseConfig* config) const;  // next to a bend with its own picture
    void MakeEdges(FriseEdges& edges);
    void RemoveEdge(FriseEdges& edges, u32 index, u32 previous, u32 before) const;
    void SetEdgeStart(FriseEdge& edge, const Vec2& position) const;
    // Returns whether it has a length
    bbool SetEdgeVector(FriseEdge& edge, const Vec2& vector) const;
    u32 GetEdgeCount() const { return m_builder->m_edgeCount; }
    bbool HasOneEdge() const { return m_builder->m_edgeCount <= 1; }
    void FinishEdges(const FriseConfig* config, FriseEdges& edges);
    void SetCorners(FriseConfig* config, FriseEdge& edge) const;
    bbool FindLowCorner(FriseEdge& edge, const FriseEdge& previous) const;
    bbool FindHighCorner(FriseEdge& edge, const FriseEdge& previous) const;
    bbool BendEdge(FriseConfig* config, FriseEdge& edge, FriseEdge& previous, f32 length, f32& cos) const;
    bbool CutEdges(FriseEdge& edge, FriseEdge& previous, const f32& cos) const;
    void GoBack(u32& index, u32& previous, const u32* list) const;
    bbool SplitEdge(FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous);
    bbool FindEdgeBefore(const FriseEdges& edges, u32 index, u32& before) const;
    bbool IsBend(const FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous) const;
    bbool AverageScale(FriseEdge& edge, FriseEdge& previous) const;
    void ConnectEdges(const FriseConfig* config, FriseEdges& edges);
    void ConnectEdge(FriseEdge& edge, FriseEdge& previous, FriseEdge* before, bbool isClosed) const;
    f32 GetMinimum(const FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous, f32 length, f32 bendLength) const;
    void UpdateLength(FriseEdge& edge) const;
    bbool IsTooShort(const FriseEdges& edges, const FriseEdge& edge, const FriseEdge& next, s32 previous, f32 length) const;
    void JoinEdge(FriseEdges& edges, u32 index, u32 next) const;
    bbool FindNext(const FriseEdges& edges, u32& index) const;
    bbool FindPrevious(const FriseEdges& edges, s32& index) const;
    // For points that are all at the same place nearly
    void MakeRing(FriseEdges& edges);

    bbool IsHole(const FriseEdge& edge) const;
    bbool Unk27BF78(const FriseEdge& edge) const;
    Vec2 GetStart(const FriseEdge& edge, f32 height) const;
    Vec2 GetEnd(const FriseEdge& edge, f32 height) const;
    Vec2 GetCorner(const FriseEdge& edge, f32 height) const;
    bbool Unk27BFA8(const FriseEdgeRun& run, const FriseEdges& edges) const;
    void CopySizes(FriseEdge& edge, FriseEdge& first, FriseEdge& last) const;
    // From the low to the high corner
    Vec2 GetStartSide(const FriseEdge& edge) const;
    Vec2 GetEndSide(const FriseEdge& edge) const;
    bbool HasSameSize(const FriseEdge& edge, const FriseEdge& next) const;
    u32 CountEdges(const FriseEdges& edges) const;
    u32 CountCutEdges(const FriseEdges& edges) const;
    bbool HasSameScale(const FriseEdge& edge, const FriseEdge& previous) const;
    void GetStartCorners(const FriseConfig* config, const FriseEdge& edge, Vec2& low, Vec2& high) const;
    void GetEndCorners(const FriseConfig* config, const FriseEdge& edge, Vec2& low, Vec2& high, u32 point) const;
    u32 GetNext(u32 index) const;
    u32 GetPrevious(u32 index) const;
    void InsertEdge(FriseEdges& edges, const FriseEdge& edge, u32 index);
    u32 FindPreviousInLoop(const FriseEdges& edges, u32 index) const;
    // Bends the edges and removes or joins those that are too short
    void FitEdges(FriseEdges& edges, bbool canCutLast);
    bbool UseOneNormal(FriseConfig* config, FriseEdges& edges) const;

    // The area at the low side of the line, which has its own picture
    void MakeFill(const FriseConfig* config, FrisePoints& points, Vector<u16>& indices);
    void SimplifyOutline(const FriseConfig* config, FrisePoints& points, FrisePoints& result) const;
    void FindOutline(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRuns& runs) const;
    f32 GetFillHeight(const FriseConfig* config, const FriseEdgeRun& run) const;
    void MakeFillBorder(FriseEdges& edges);
    void GetColors(const FriseConfig::Texture& texture, u32& high, u32& low) const;
    void AddStillQuad(Vector<u16>& indices, const Vec2* positions, const Vec2* texturePositions, const u32* colors, bbool isFirst, const f32* depths);
    void Unk2985FC(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun* previous, const FriseEdgeRun& run, bbool unk, f32 previousHeight, f32 height, f32 unk2) const;

    // For the kinds of friezes
    bbool Unk27E7E0(FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous);
    bbool Unk2888D0(FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous);
    bbool Unk280670(const FriseEdges& edges, u32 index, u32 previous, u32 before) const;
    void UpdateSides() const;
    u32 GetSide(const Vec2& direction) const;
    u32 FindFirstSide(const FriseEdges& edges) const;
    FriseEdge MakeCorner(FriseEdges& edges, const FriseConfig* config, u32 index, u32 previousIndex) const;
    bbool MakeSideRuns(const FriseEdges& edges, FriseEdgeRuns& runs);
    void AddSides(const FriseEdges& edges, const FriseEdgeRuns& runs, FriseSideTexture* textures);
    void AddBend(const FriseConfig* config, Vector<u16>& indices, const FriseEdge& edge, const FriseEdge& previous, FriseBendTexture& texture, u32 high, u32 low, f32 position, bbool isLeft);
    u32 FindFirstWideSide(const FriseEdges& edges) const;
    bbool MakeWideSideRuns(const FriseEdges& edges, FriseEdgeRuns& runs);
    void AddWideSides(const FriseEdges& edges, const FriseEdgeRuns& runs);
    u32 GetFullSide(const Vec2& direction) const;
    u32 FindFirstFullSide(const FriseEdges& edges, f32 length) const;
    bbool MakeFullSideRuns(const FriseEdges& edges, FriseEdgeRuns& runs);
    void AddFullSides(const FriseEdges& edges, const FriseEdgeRuns& runs);
    void AddFullBend(const FriseConfig* config, Vector<u16>& indices, const FriseEdge& edge, const FriseEdge& previous, const Vec2* texturePositions, u32 high, u32 low, bbool isLeft);
    bbool HasOwnEnds(const FriseConfig* config) const;
    void MakeFullSideLines(const FriseEdges& edges, const FriseEdgeRuns& runs, const FriseCollisionRuns& lines);
    void Unk298010(FrisePoints& points, const FriseEdge& previous, const FriseEdge& edge, u32 unk, const Vec2& between, f32 previousHeight, f32 height, f32 unk2) const;
    void AddSingle(const FriseEdges& edges, const FriseEdgeRuns& runs);
    void Unk29B754(FriseEdges& edges, FriseEdgeRuns& runs);
    void AddQuad(Vector<u16>& indices, const u16& first, const u16& second, bbool isLeft);
    void MakeSideLines(const FriseEdges& edges, const FriseEdgeRuns& runs, const FriseCollisionRuns& lines);
    bbool Unk29B6CC(FriseEdges& edges, FriseEdgeRuns& runs);
    f32 Unk29B348();
    void Unk296C28(const FriseConfig* config, const FriseEdges& edges, const FriseEdgeRun& run, Vector<u16>& indices, u32 startHigh, u32 startLow, u32 endHigh, u32 endLow, u16& firstHigh, u16& firstLow, const Vec2& highPosition, const Vec2& lowPosition, f32 direction);
    // For those that are made from a part of a texture
    void AddShape(const TextureShape* shape, const ShapeDetail* detail, s32 texture);
    void AddPolygon(const TextureShape* shape, const ShapeDetail* detail, s32 texture);
    void MakeStrip(const FriseConfig* config, const TextureShape* shape, FriseEdges& edges, FriseEdgeRuns& runs);
    void StretchEdges(FriseEdges& edges, f32 length);
    f32 FitHeight(const FriseConfig* config, const FriseEdges& edges, const Vec2& high, const Vec2& low);
    void FindShape(const FriseConfig::Texture& texture, const TextureShape*& shape, const ShapeDetail*& detail);
    void FitRun(const FriseEdges& edges, FriseEdgeRun& run);
    void AddStrip(const FriseEdges& edges, const FriseEdgeRun& run, Vec2& high, Vec2& low);
    f32 GetWaveAngle(const FriseConfig* config) const;
    void SetWave(const FriseConfig::Wave& wave, SerializedVertexDetail& vertex);
    bbool Unk28853C(const FriseEdges& edges, FriseEdgeRuns& runs);
    void Unk29ADDC(const FriseConfig* config, const FriseEdges& edges, FriseEdgeRun& run);
    void Unk28FB64(const FriseConfig::Texture& texture, u32& startHigh, u32& startLow, u32& endHigh, u32& endLow, bbool unk) const;
    void Unk292E14(const FriseConfig* config, const FriseEdges& edges, const FriseEdgeRun& run, Vector<u16>& indices, u32 startHigh, u32 startLow, u32 endHigh, u32 endLow, u16& firstHigh, u16& firstLow, const Vec2& highPosition, const Vec2& lowPosition, f32 direction);

    // For those with a picture at each end
    f32 GetEndLength(f32 scale) const;
    void ShortenEnds(FriseEdges& edges, f32 start, f32 end);
    bbool MakeRun(const FriseEdges& edges, FriseEdgeRuns& runs);
    void AddWithEnds(f32 scale, const FriseEdges& edges, const FriseEdgeRuns& runs, const Vec2& start, const Vec2& end);
    void GetQuarters(Vec2& start, Vec2& end) const;
    void GetHalves(Vec2& start, Vec2& end) const;
    void GetStartQuad(const FriseConfig* config, const FriseEdge& edge, Vec2* positions, f32 height, bbool isOnly, f32 length, f32* depths) const;
    void GetEndQuad(const FriseConfig* config, const FriseEdge& edge, Vec2* positions, f32 height, bbool isOnly, f32 length, f32* depths) const;
    void GetStartColors(u32* colors, u32 low, u32 high, u32 endLow, u32 endHigh) const;
    void GetEndColors(u32* colors, u32 low, u32 high, u32 endLow, u32 endHigh) const;
    void AddMovingQuad(const FriseConfig::Wave& wave, Vector<u16>& indices, const Vec2* positions, const Vec2* texturePositions, const u32* colors, bbool isFirst, bbool isStartMoving, bbool isEndMoving, const f32* depths);
    // The last vertex from index on that moves, or -1
    u32 FindMovingVertex(u32 index) const;
    void CopyWave(SerializedVertexDetail& vertex, const SerializedVertexDetail& from) const;
    void Unk29B434(const FriseConfig* config, const FriseEdges& edges, FriseEdgeRun& run);

    // For those that are a fluid
    bbool MakeFluidRuns(const FriseEdges& edges, FriseEdgeRuns& runs);
    bbool HasFluid(const FriseEdge& edge) const { return edge.m_isCut ? 0 : !Unk27BF78(edge); }
    bbool HasFluidBefore(const FriseEdges& edges, u32 index) const
    {
        u32 previous;
        if (index)
            previous = index - 1;
        else if (m_points.IsLoop())
            previous = (index + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount;
        else
            return 0;
        return HasFluid(edges[previous]);
    }
    s32 FindFluid(const FriseEdges& edges) const
    {
        for (u32 i = 0; i < m_builder->m_edgeCount; ++i)
        {
            if (HasFluid(edges[i]))
                return i;
        }
        return -1;
    }
    void AddFluid(const FriseEdges& edges, const FriseEdgeRuns& runs);
    void SetFluidColors(const FriseConfig::Texture& texture, Vector<FluidSide>& sides) const;
    void AddFluidLines(FriseConfig* config, u32 line);
    void AddFluidOutline(const FriseEdges& edges);

    bbool Unk28A96C(const FriseEdges& edges, u32 index, u32 previous, u32 before) const;
    bbool Unk28F4D8(const FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous, u32 before) const;
    bbool IsSolid(const FriseConfig* config, const FriseEdge& edge, s32 texture) const;
    f32 GetCollisionHeight(const FriseConfig* config, const FriseEdgeRun& run, const FriseCollisionRun& line) const;
    const Path* GetCollisionMaterial(const FriseConfig* config, s32 texture) const;
    // Changes the first run and edge to those after a hole, if there is one
    void FindFirstEdge(const FriseConfig* config, const FriseEdges& edges, const FriseEdgeRuns& runs, u32& run, u32& edge) const NEVER_INLINE;
    bbool FindHole(const FriseEdges& edges, const FriseEdgeRun& run, u32& firstRun, u32& firstEdge, u32 runCount) const;
    void StartLine(const FriseConfig* config, const FriseEdgeRuns& runs, FriseCollisionRun& line, u32 run, u32 edge, u32 offset) const NEVER_INLINE;
    void AddEdge(const FriseConfig* config, const FriseEdgeRuns& runs, FriseCollisionRun& line, u32 run, u32 edge, u32 offset, u32& lastRun, bbool& isOpen) const;
    void EndLine(const FriseConfig* config, const FriseEdgeRuns& runs, FriseCollisionRuns& lines, FriseCollisionRun& line, u32 lastRun, bbool& isOpen, u32 rest) const;
    bbool FindLines(const FriseEdges& edges, const FriseEdgeRuns& runs, FriseCollisionRuns& lines);
    void TurnRuns(FriseEdgeRuns& runs, FriseCollisionRuns& lines);
    void MakeLines(const FriseEdges& edges, const FriseEdgeRuns& runs, const FriseCollisionRuns& lines);
    Vec2 GetPointBetween(const FriseConfig::Texture& texture, const FriseCollisionRun& line, const FriseEdge& edge, const FriseEdge& previous, f32 height, f32 previousHeight) const;
    void AddPointsBetween(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun& run, const FriseCollisionRun& line, u32 unk, f32 height, f32 previousHeight) const;
    void AddFirstPoints(const FriseConfig* config, const FriseEdges& edges, FrisePoints& points, const FriseEdge& edge, u32 index, const FriseCollisionRun& line, f32 height) const;
    void AddLastPoints(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, u32 index, const FriseCollisionRun& line, f32 height) const;
    u32 AddSecondSide(FriseCollisionRuns& lines, const FriseConfig* config) const;
    void Flip(FriseCollisionRun& line) const;
    static void FindLooseEnds(const Vector<Frise*>& frises, SmallVector<PolyLine*, 1, 5>& lines);
    void Unk297A64(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun& run, u32 offset, u32 rest, bbool unk, f32 height, f32 unk2) const;
    void Unk297C28(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun& run, u32 offset, u32 rest, bbool unk, f32 height) const;
    void Unk298AC0(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun& previous, const FriseEdgeRun& run, bbool unk, f32 height, f32 previousHeight) const;
    void Unk299000(Vec2& end, Vec2& start, Vec2& between, const FriseEdge& edge, const FriseEdge& previous, f32 height, f32 previousHeight) const;
    void Unk299144(FrisePoints& points, const FriseEdges& edges, u32 index, f32 height, f32 previousHeight) const;
    void Unk299368(FrisePoints& points, const FriseEdges& edges, u32 index, f32 height, f32 nextHeight) const;
    void Unk299A74(const FriseConfig* config, FrisePoints& points, const FriseEdge& edge, f32 height) const;
    void Unk299B5C(const FriseConfig* config, FrisePoints& points, const FriseEdge& edge, u32 point, f32 height) const;

    f32 m_unkA0;
    PointList m_points;
    u32 m_unkBC;
    bbool m_unkC0;
    PrimitiveParameters m_parameters;
    PrimitiveParameters m_drawnParameters;
    f32 m_unk10C;
    f32 m_unk110;
    u8 m_unk114;
    u8 m_unk115;
    f32 m_unk118;
    Vec2 m_unk11C;
    Vec2 m_unk124;
    f32 m_unk12C;
    u32 m_unk130;
    u32 m_unk134;
    f32 m_unk138;
    bbool m_unk13C;
    Mode m_mode;
    bbool m_unk144;
    bbool m_unk148;
    Path m_unk14C;
    GFXMaterialShader_Template* m_shader;
    bbool m_unk168;
    Vec2Triple m_unk16C;
    f32 m_unk184;
    f32 m_unk188;
    f32 m_unk18C;
    FriseBuilder* m_builder;
    bbool m_unk194;
    bbool m_unk198;
    u32 m_unk19C_0 : 1;
    u32 m_unk19C_1 : 1;
    u32 m_unk19C_2 : 1;
    bbool m_isLineAdded;
    f32 m_unk1A4;
    FriseGeometry m_geometry;
    FriseFluid* m_fluid;
    FriseMovingMesh* m_movingMesh;
    FriseStillMesh* m_stillMesh;
    FriseOverlayMesh* m_overlayMesh;
    FriseCollision* m_collision;
    PointList m_unk208;
    PolyLine m_line;
    Color m_unk284;
    Color m_unk294;
    f32 m_unk2A4;
    f32 m_unk2A8;
    u32 m_unk2AC;
    u32 m_unk2B0;
    Vector<ObjectReference> m_unk2B4;
};

}  // namespace engine

#endif  // ENGINE_FRISE_H
