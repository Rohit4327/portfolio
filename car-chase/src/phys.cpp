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
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/ContactListener.h>
using namespace JPH;
namespace {
enum : ObjectLayer { L_STATIC, L_MOVE, L_KIN };
struct BPL final : BroadPhaseLayerInterface { uint GetNumBroadPhaseLayers() const override { return 2; } BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer l) const override { return BroadPhaseLayer(l == L_STATIC ? 0 : 1); }
  const char* GetBroadPhaseLayerName(BroadPhaseLayer) const override { return "l"; } };
struct OvB final : ObjectVsBroadPhaseLayerFilter { bool ShouldCollide(ObjectLayer a, BroadPhaseLayer b) const override { return a == L_MOVE || (a != L_STATIC && b == BroadPhaseLayer(1)); } };
struct OvO final : ObjectLayerPairFilter { bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override { return a == L_MOVE || b == L_MOVE; } };
Vec3 J(vec3 v) { return Vec3(v.x, v.y, v.z); } vec3 V(Vec3 v) { return {v.GetX(), v.GetY(), v.GetZ()}; } Quat J(quat q) { return Quat(q.x, q.y, q.z, q.w).Normalized(); } quat V(Quat q) { return {q.GetW(), q.GetX(), q.GetY(), q.GetZ()}; }
struct Boot { Boot() { RegisterDefaultAllocator(); Factory::sInstance = new Factory(); RegisterTypes(); } };
void boot() { static Boot b; }
}
struct Phys::Impl : ContactListener {
  BPL bpl; OvB ovb; OvO ovo; PhysicsSystem sys; TempAllocatorImpl tmp{64 << 20}; JobSystemSingleThreaded jobs{cMaxPhysicsJobs}; std::vector<BodyID> ids; std::vector<Hit3>* out = nullptr;
  int put(BodyCreationSettings& s, bool wake) { s.mUserData = ids.size(); BodyInterface& b = sys.GetBodyInterfaceNoLock(); BodyID i = b.CreateAndAddBody(s, wake ? EActivation::Activate : EActivation::DontActivate); if (i.IsInvalid()) { fprintf(stderr, "out of bodies\n"); exit(1); } ids.push_back(i); return int(ids.size()) - 1; }
  void OnContactAdded(const Body& a, const Body& b, const ContactManifold& m, ContactSettings&) override { if (!out) return; RVec3 p = m.GetWorldSpaceContactPointOn1(0); Vec3 dv = a.GetPointVelocity(p) - b.GetPointVelocity(p); float s = dv.Length(); if (s > .8f) out->push_back({int(a.GetUserData()), int(b.GetUserData()), V(Vec3(p)), V(m.mWorldSpaceNormal), s}); }
};
Phys::Phys() { boot(); d = std::make_unique<Impl>(); d->sys.Init(8192, 0, 32768, 16384, d->bpl, d->ovb, d->ovo); d->sys.SetGravity(Vec3(0, -9.81f, 0)); d->sys.SetContactListener(d.get()); d->out = &hits; PhysicsSettings s = d->sys.GetPhysicsSettings(); s.mNumVelocitySteps = 8; s.mNumPositionSteps = 3; d->sys.SetPhysicsSettings(s); }
Phys::~Phys() = default;
int Phys::wall(vec3 h, vec3 c, float yaw) { BodyCreationSettings s(new BoxShape(J(vmax(h, vec3(.06f))), .02f), RVec3(J(c)), Quat::sRotation(Vec3::sAxisY(), yaw), EMotionType::Static, L_STATIC); s.mFriction = .55f; s.mRestitution = .15f; return d->put(s, false); }
int Phys::ground(float y, float size) { return wall({size, 2, size}, {0, y - 2, 0}, 0); }
static BodyCreationSettings mk(const Shape* sh, const mat34& x, float mass, EMotionType t, ObjectLayer l, float fr, float re) { BodyCreationSettings s(sh, RVec3(J(x.t)), J(toQuat(x)), t, l); s.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia; s.mMassPropertiesOverride.mMass = mass; s.mFriction = fr; s.mRestitution = re; s.mLinearDamping = .02f; s.mAngularDamping = .12f; s.mMaxAngularVelocity = 40; s.mAllowSleeping = true; return s; }
int Phys::body(const std::vector<PBox>& P, const mat34& x, float mass, float fr, float re, float cyl, float drop) {
  Ref<Shape> sh; auto box = [](const PBox& b) { vec3 h = vmax(b.half, vec3(.012f)); return new BoxShape(J(h), std::min(.02f, std::min(h.x, std::min(h.y, h.z)) * .5f)); };
  if (cyl > 0) sh = new RotatedTranslatedShape(J(P[0].c), Quat::sIdentity(), new CylinderShape(P[0].half.y, cyl, std::min(.02f, cyl * .2f))); else if (P.size() == 1) sh = new RotatedTranslatedShape(J(P[0].c), Quat::sIdentity(), box(P[0])); else { StaticCompoundShapeSettings s; for (auto& b : P) s.AddShape(J(b.c), Quat::sIdentity(), box(b)); sh = s.Create().Get(); }
  if (drop != 0) sh = OffsetCenterOfMassShapeSettings(Vec3(0, -drop, 0), sh).Create().Get(); BodyCreationSettings s = mk(sh, x, mass, EMotionType::Dynamic, L_MOVE, fr, re); return d->put(s, false); }
int Phys::ball(float r, const mat34& x, float mass) { BodyCreationSettings s = mk(new SphereShape(r), x, mass, EMotionType::Dynamic, L_MOVE, .5f, .35f); s.mAngularDamping = .5f; return d->put(s, false); }
int Phys::hull(const std::vector<vec3>& pts, const mat34& x, float mass, float drop, bool kin, float fr, float re) { Array<Vec3> a; for (vec3 p : pts) a.push_back(J(p)); auto r = ConvexHullShapeSettings(a, .02f).Create(); if (r.HasError()) { fprintf(stderr, "hull: %s\n", r.GetError().c_str()); exit(1); } Ref<Shape> sh = r.Get(); if (drop != 0) sh = OffsetCenterOfMassShapeSettings(Vec3(0, -drop, 0), sh).Create().Get(); BodyCreationSettings s = mk(sh, x, mass, kin ? EMotionType::Kinematic : EMotionType::Dynamic, kin ? L_KIN : L_MOVE, fr, re); s.mAllowDynamicOrKinematic = true; if (kin) s.mAllowSleeping = false; else s.mMotionQuality = EMotionQuality::LinearCast; return d->put(s, kin); }
void Phys::drive(int i, vec3 p, quat q, float dt) { d->sys.GetBodyInterfaceNoLock().MoveKinematic(d->ids[i], RVec3(J(p)), J(q), dt); }
void Phys::release(int i, vec3 v, vec3 w) { auto& b = d->sys.GetBodyInterfaceNoLock(); BodyID k = d->ids[i]; b.SetObjectLayer(k, L_MOVE); b.SetMotionType(k, EMotionType::Dynamic, EActivation::Activate); b.SetMotionQuality(k, EMotionQuality::LinearCast); b.SetLinearAndAngularVelocity(k, J(v), J(w)); }
void Phys::kick(int i, vec3 dv, vec3 dw) { auto& b = d->sys.GetBodyInterfaceNoLock(); BodyID k = d->ids[i]; b.ActivateBody(k); b.SetLinearAndAngularVelocity(k, b.GetLinearVelocity(k) + J(dv), b.GetAngularVelocity(k) + J(dw)); }
void Phys::sleep(int i) { d->sys.GetBodyInterfaceNoLock().DeactivateBody(d->ids[i]); }
void Phys::remove(int i) { auto& b = d->sys.GetBodyInterfaceNoLock(); if (b.IsAdded(d->ids[i])) b.RemoveBody(d->ids[i]); }
void Phys::setDamping(int i, float l, float a) { BodyLockWrite k(d->sys.GetBodyLockInterfaceNoLock(), d->ids[i]); if (k.Succeeded() && !k.GetBody().IsStatic()) { auto* m = k.GetBody().GetMotionProperties(); m->SetLinearDamping(l); m->SetAngularDamping(a); } }
void Phys::step(float dt) { hits.clear(); d->sys.Update(dt, 1, &d->tmp, &d->jobs); }
bool Phys::active(int i) const { return d->sys.GetBodyInterfaceNoLock().IsActive(d->ids[i]); }
mat34 Phys::pose(int i) const { RVec3 p; Quat q; d->sys.GetBodyInterfaceNoLock().GetPositionAndRotation(d->ids[i], p, q); return toMat(V(q), V(Vec3(p))); }
vec3 Phys::vel(int i) const { return V(d->sys.GetBodyInterfaceNoLock().GetLinearVelocity(d->ids[i])); }
vec3 Phys::spin(int i) const { return V(d->sys.GetBodyInterfaceNoLock().GetAngularVelocity(d->ids[i])); }
