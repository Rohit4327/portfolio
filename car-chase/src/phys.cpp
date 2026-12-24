#include "phys.h"
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
using namespace JPH;
namespace {
enum : ObjectLayer { L_STATIC, L_FLOOR, L_MOVE, L_KIN, L_CAR, L_GHOST };
struct BPL final : BroadPhaseLayerInterface { uint GetNumBroadPhaseLayers() const override { return 2; } BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer l) const override { return BroadPhaseLayer(l <= L_FLOOR ? 0 : 1); }
  const char* GetBroadPhaseLayerName(BroadPhaseLayer) const override { return "l"; } };
struct OvB final : ObjectVsBroadPhaseLayerFilter { bool ShouldCollide(ObjectLayer a, BroadPhaseLayer b) const override { if (a == L_GHOST) return false; return a == L_MOVE || a == L_CAR || (a == L_KIN && b == BroadPhaseLayer(1)); } };
struct OvO final : ObjectLayerPairFilter { bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override { if (a == L_GHOST || b == L_GHOST) return false; if (a == L_MOVE || b == L_MOVE) return true; if (a != L_CAR) std::swap(a, b); return a == L_CAR && b != L_FLOOR; } };
Vec3 J(vec3 v) { return Vec3(v.x, v.y, v.z); } vec3 V(Vec3 v) { return {v.GetX(), v.GetY(), v.GetZ()}; } Quat J(quat q) { return Quat(q.x, q.y, q.z, q.w).Normalized(); } quat V(Quat q) { return {q.GetW(), q.GetX(), q.GetY(), q.GetZ()}; }
struct Boot { Boot() { RegisterDefaultAllocator(); Factory::sInstance = new Factory(); RegisterTypes(); } };
void boot() { static Boot b; }
}
struct Phys::Impl : ContactListener {
  BPL bpl; OvB ovb; OvO ovo; PhysicsSystem sys; TempAllocatorImpl tmp{64 << 20}; JobSystemSingleThreaded jobs{cMaxPhysicsJobs}; std::vector<BodyID> ids; std::vector<Hit3>* out = nullptr;
  int put(BodyCreationSettings& s, bool wake) { s.mUserData = ids.size(); isCar.push_back(0); BodyInterface& b = sys.GetBodyInterfaceNoLock(); BodyID i = b.CreateAndAddBody(s, wake ? EActivation::Activate : EActivation::DontActivate); if (i.IsInvalid()) { fprintf(stderr, "out of bodies\n"); exit(1); } ids.push_back(i); return int(ids.size()) - 1; }
  std::vector<u8> isCar; std::unordered_map<u64, size_t> live; // this step's contacts by pair, so the solver's answer finds its record
  void note(const Body& a, const Body& b, const ContactManifold& m, ContactSettings& io, bool fresh) { if (!out) return; int i = int(a.GetUserData()), j = int(b.GetUserData()); bool car = isCar[i] || isCar[j]; if (!fresh && !car) return; RVec3 p = m.GetWorldSpaceContactPointOn1(0); for (uint k = 1; k < m.mRelativeContactPointsOn1.size(); k++) p += m.GetWorldSpaceContactPointOn1(k); p /= float(m.mRelativeContactPointsOn1.size()); Vec3 dv = a.GetPointVelocity(p) - b.GetPointVelocity(p); float s = dv.Length(); if (s < (car ? .15f : .8f)) return;
    if (isCar[i] != isCar[j]) { const Body &c = isCar[i] ? a : b, &o = isCar[i] ? b : a; if (c.IsDynamic() && o.IsDynamic()) { float k = sat(o.GetMotionProperties()->GetInverseMass() * 90 - .4f); /* a crate can't lift or turn a car */ (isCar[i] ? io.mInvMassScale1 : io.mInvMassScale2) = 1 - .6f * k; (isCar[i] ? io.mInvInertiaScale1 : io.mInvInertiaScale2) = 1 - .92f * k; } }
    if (car) { ObjectLayer x = a.GetObjectLayer(), y = b.GetObjectLayer(); if ((x == L_CAR && y == L_KIN) || (x == L_KIN && y == L_CAR)) io.mIsSensor = true; /* a bike's rail can't stop a car, the touch is only reported */ else io.mReportContactSolved = true; live[u64(i) << 32 | u32(j)] = out->size(); } out->push_back({i, j, V(Vec3(p)), V(m.mWorldSpaceNormal), s, V(dv), 0, fresh}); }
  void OnContactAdded(const Body& a, const Body& b, const ContactManifold& m, ContactSettings& io) override { note(a, b, m, io, true); }
  void OnContactPersisted(const Body& a, const Body& b, const ContactManifold& m, ContactSettings& io) override { note(a, b, m, io, false); }
  void OnContactSolved(const Body& a, const Body& b, const SolvedContactManifold& m) override { auto it = live.find(u64(a.GetUserData()) << 32 | u32(b.GetUserData())); if (it == live.end()) return; float J = 0; for (auto& q : m.mRelativeContactPoints) J += q.GetW(); (*out)[it->second].J += std::max(0.f, J); }
};
Phys::Phys() { boot(); d = std::make_unique<Impl>(); d->sys.Init(8192, 0, 32768, 16384, d->bpl, d->ovb, d->ovo); d->sys.SetGravity(Vec3(0, -9.81f, 0)); d->sys.SetContactListener(d.get()); d->out = &hits; PhysicsSettings s = d->sys.GetPhysicsSettings(); s.mNumVelocitySteps = 8; s.mNumPositionSteps = 3; d->sys.SetPhysicsSettings(s); }
Phys::~Phys() = default;
int Phys::wall(vec3 h, vec3 c, float yaw, bool floor, float fr) { BodyCreationSettings s(new BoxShape(J(vmax(h, vec3(.06f))), .02f), RVec3(J(c)), Quat::sRotation(Vec3::sAxisY(), yaw), EMotionType::Static, floor ? L_FLOOR : L_STATIC); s.mFriction = fr; s.mRestitution = .06f; return d->put(s, false); }
int Phys::fence(const std::vector<vec3>& f, float h, vec3 from, float fr) { TriangleList t; for (size_t i = 0; i + 1 < f.size(); i++) { vec3 a = f[i], b = f[i + 1], c = b + vec3(0, h, 0), d = a + vec3(0, h, 0); if (dot(cross(b - a, c - a), from - a) < 0) { std::swap(a, b); std::swap(c, d); } auto F = [](vec3 v) { return Float3(v.x, v.y, v.z); }; t.push_back(Triangle(F(a), F(b), F(c))); t.push_back(Triangle(F(a), F(c), F(d))); } auto r = MeshShapeSettings(t).Create(); if (r.HasError()) { fprintf(stderr, "fence: %s\n", r.GetError().c_str()); exit(1); } BodyCreationSettings s(r.Get(), RVec3::sZero(), Quat::sIdentity(), EMotionType::Static, L_STATIC); s.mFriction = fr; s.mRestitution = .04f; return d->put(s, false); } // one seamless surface: a car sliding along it never catches on a joint
int Phys::ground(float y, float size) { return wall({size, 2, size}, {0, y - 2, 0}, 0, true); }
static BodyCreationSettings mk(const Shape* sh, const mat34& x, float mass, EMotionType t, ObjectLayer l, float fr, float re) { BodyCreationSettings s(sh, RVec3(J(x.t)), J(toQuat(x)), t, l); s.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia; s.mMassPropertiesOverride.mMass = mass; s.mFriction = fr; s.mRestitution = re; s.mLinearDamping = .02f; s.mAngularDamping = .12f; s.mMaxAngularVelocity = 40; s.mAllowSleeping = true; return s; }
int Phys::body(const std::vector<PBox>& P, const mat34& x, float mass, float fr, float re, float cyl, float drop) {
  Ref<Shape> sh; auto box = [](const PBox& b) { vec3 h = vmax(b.half, vec3(.012f)); return new BoxShape(J(h), std::min(.02f, std::min(h.x, std::min(h.y, h.z)) * .5f)); };
  if (cyl > 0) sh = new RotatedTranslatedShape(J(P[0].c), Quat::sIdentity(), new CylinderShape(P[0].half.y, cyl, std::min(.02f, cyl * .2f))); else if (P.size() == 1) sh = new RotatedTranslatedShape(J(P[0].c), Quat::sIdentity(), box(P[0])); else { StaticCompoundShapeSettings s; for (auto& b : P) s.AddShape(J(b.c), Quat::sIdentity(), box(b)); sh = s.Create().Get(); }
  if (drop != 0) sh = OffsetCenterOfMassShapeSettings(Vec3(0, -drop, 0), sh).Create().Get(); BodyCreationSettings s = mk(sh, x, mass, EMotionType::Dynamic, L_MOVE, fr, re); return d->put(s, false); }
int Phys::ball(float r, const mat34& x, float mass) { BodyCreationSettings s = mk(new SphereShape(r), x, mass, EMotionType::Dynamic, L_MOVE, .5f, .35f); s.mAngularDamping = .5f; return d->put(s, false); }
int Phys::hull(const std::vector<vec3>& pts, const mat34& x, float mass, float drop, bool kin, float fr, float re) { Array<Vec3> a; for (vec3 p : pts) a.push_back(J(p)); auto r = ConvexHullShapeSettings(a, .02f).Create(); if (r.HasError()) { fprintf(stderr, "hull: %s\n", r.GetError().c_str()); exit(1); } Ref<Shape> sh = r.Get(); if (drop != 0) sh = OffsetCenterOfMassShapeSettings(Vec3(0, -drop, 0), sh).Create().Get(); BodyCreationSettings s = mk(sh, x, mass, kin ? EMotionType::Kinematic : EMotionType::Dynamic, kin ? L_KIN : L_MOVE, fr, re); s.mAllowDynamicOrKinematic = true; if (kin) s.mAllowSleeping = false; else s.mMotionQuality = EMotionQuality::LinearCast; int k = d->put(s, kin); d->isCar[k] = 1; return k; }
int Phys::puppet(const std::vector<vec3>& pts, const mat34& x, float mass, vec3 com, vec3& I) { Array<Vec3> a; for (vec3 p : pts) a.push_back(J(p)); auto r = ConvexHullShapeSettings(a, .02f).Create(); if (r.HasError()) { fprintf(stderr, "hull: %s\n", r.GetError().c_str()); exit(1); } Ref<Shape> sh = r.Get(); sh = OffsetCenterOfMassShapeSettings(J(com) - sh->GetCenterOfMass(), sh).Create().Get();
  BodyCreationSettings s = mk(sh, x, mass, EMotionType::Dynamic, L_CAR, .30f, .06f); s.mAllowSleeping = false; s.mEnhancedInternalEdgeRemoval = true; s.mLinearDamping = 0; s.mAngularDamping = .05f; s.mMotionQuality = EMotionQuality::LinearCast; int k = d->put(s, true); d->isCar[k] = 1; MassProperties m = sh->GetMassProperties(); m.ScaleToMass(mass); I = {m.mInertia(0, 0), m.mInertia(1, 1), m.mInertia(2, 2)}; return k; }
int Phys::wheel(float r, float w, const mat34& x, float mass) { Ref<Shape> sh = new RotatedTranslatedShape(Vec3::sZero(), Quat::sRotation(Vec3::sAxisZ(), JPH_PI * .5f), new CylinderShape(w * .5f, r, .02f)); BodyCreationSettings s = mk(sh, x, mass, EMotionType::Dynamic, L_MOVE, .7f, .45f); s.mMotionQuality = EMotionQuality::LinearCast; s.mMaxAngularVelocity = 120; s.mAngularDamping = .03f; return d->put(s, true); }
void Phys::push(int i, vec3 F, vec3 at) { d->sys.GetBodyInterfaceNoLock().AddForce(d->ids[i], J(F), RVec3(J(at))); }
void Phys::turn(int i, vec3 T) { d->sys.GetBodyInterfaceNoLock().AddTorque(d->ids[i], J(T)); }
vec3 Phys::velAt(int i, vec3 p) const { return V(d->sys.GetBodyInterfaceNoLock().GetPointVelocity(d->ids[i], RVec3(J(p)))); }
void Phys::ghost(int i, bool on) { auto& b = d->sys.GetBodyInterfaceNoLock(); b.SetObjectLayer(d->ids[i], on ? L_GHOST : L_CAR); }
void Phys::place(int i, const mat34& x, vec3 v, vec3 w) { auto& b = d->sys.GetBodyInterfaceNoLock(); quat q = toQuat(x); b.SetPositionRotationAndVelocity(d->ids[i], RVec3(J(x.t)), Quat(q.x, q.y, q.z, q.w), J(v), J(w)); }
void Phys::letGo(int i) { d->sys.GetBodyInterfaceNoLock().SetObjectLayer(d->ids[i], L_MOVE); }
bool Phys::ray(vec3 o, vec3 dir, float& t, vec3& n) const { RRayCast r{RVec3(J(o)), J(dir) * t}; RayCastResult h; if (!d->sys.GetNarrowPhaseQueryNoLock().CastRay(r, h, SpecifiedBroadPhaseLayerFilter(BroadPhaseLayer(0)))) return false; RVec3 p = r.GetPointOnRay(h.mFraction); t *= h.mFraction; BodyLockRead k(d->sys.GetBodyLockInterfaceNoLock(), h.mBodyID); if (k.Succeeded()) n = V(k.GetBody().GetWorldSpaceSurfaceNormal(h.mSubShapeID2, p)); return true; }
void Phys::drive(int i, vec3 p, quat q, float dt) { d->sys.GetBodyInterfaceNoLock().MoveKinematic(d->ids[i], RVec3(J(p)), J(q), dt); }
void Phys::release(int i, vec3 v, vec3 w) { auto& b = d->sys.GetBodyInterfaceNoLock(); BodyID k = d->ids[i]; b.SetObjectLayer(k, L_MOVE); b.SetMotionType(k, EMotionType::Dynamic, EActivation::Activate); b.SetMotionQuality(k, EMotionQuality::LinearCast); b.SetLinearAndAngularVelocity(k, J(v), J(w)); }
void Phys::kick(int i, vec3 dv, vec3 dw) { auto& b = d->sys.GetBodyInterfaceNoLock(); BodyID k = d->ids[i]; b.ActivateBody(k); b.SetLinearAndAngularVelocity(k, b.GetLinearVelocity(k) + J(dv), b.GetAngularVelocity(k) + J(dw)); }
void Phys::sleep(int i) { d->sys.GetBodyInterfaceNoLock().DeactivateBody(d->ids[i]); }
void Phys::remove(int i) { auto& b = d->sys.GetBodyInterfaceNoLock(); if (b.IsAdded(d->ids[i])) b.RemoveBody(d->ids[i]); }
void Phys::setDamping(int i, float l, float a) { BodyLockWrite k(d->sys.GetBodyLockInterfaceNoLock(), d->ids[i]); if (k.Succeeded() && !k.GetBody().IsStatic()) { auto* m = k.GetBody().GetMotionProperties(); m->SetLinearDamping(l); m->SetAngularDamping(a); } }
void Phys::step(float dt) { hits.clear(); d->live.clear(); d->sys.Update(dt, 1, &d->tmp, &d->jobs); }
bool Phys::active(int i) const { return d->sys.GetBodyInterfaceNoLock().IsActive(d->ids[i]); }
mat34 Phys::pose(int i) const { RVec3 p; Quat q; d->sys.GetBodyInterfaceNoLock().GetPositionAndRotation(d->ids[i], p, q); return toMat(V(q), V(Vec3(p))); }
vec3 Phys::vel(int i) const { return V(d->sys.GetBodyInterfaceNoLock().GetLinearVelocity(d->ids[i])); }
vec3 Phys::spin(int i) const { return V(d->sys.GetBodyInterfaceNoLock().GetAngularVelocity(d->ids[i])); }
