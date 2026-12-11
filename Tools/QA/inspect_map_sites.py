"""맵 조사(읽기 전용). run_review.py mapinspect <label>.
해초 은신처(AbyssSite_4) 주변 메시, 정비소 바닥·덱·문턱 높이를 Saved/Automation/Review/MapInspect/sites.json에 기록한다."""
import json
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out = root / "Saved/Automation/Review/MapInspect"; out.mkdir(parents=True, exist_ok=True)
u.EditorLoadingAndSavingUtils.load_map("/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2")
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()


def info(a):
    o, e = a.get_actor_bounds(False)
    c = a.get_component_by_class(u.StaticMeshComponent)
    m = c.get_editor_property("static_mesh") if c else None
    mats = [x.get_name() for x in c.get_materials()] if c else []
    return dict(name=a.get_actor_label(), mesh=m.get_name() if m else None, mats=mats[:4], tags=[str(t) for t in a.tags][:6],
                loc=[round(v) for v in (a.get_actor_location().x, a.get_actor_location().y, a.get_actor_location().z)],
                min=[round(o.x - e.x), round(o.y - e.y), round(o.z - e.z)], max=[round(o.x + e.x), round(o.y + e.y), round(o.z + e.z)])


kelp = [a for a in actors if "AbyssSite_4" in [str(t) for t in a.tags]]
res = {"kelp": []}
for k in kelp:
    p = k.get_actor_location()
    near = [info(a) for a in actors if a != k and (a.get_actor_location() - p).length() < 400 and a.get_component_by_class(u.StaticMeshComponent)]
    res["kelp"].append(dict(site=info(k), near=near[:12]))
bay = [info(a) for a in actors if "AbyssInterior_RepairBay" in [str(t) for t in a.tags] or a.get_actor_label().startswith(("ES_Bay", "ES_ServiceHub", "Harbor_", "Pod_Harbor"))]
res["bay"] = bay
res["spawn"] = [info(a) for a in actors if "AbyssPlayerSpawn" in [str(t) for t in a.tags]]
# ST-059 배경 건물 조사: 큰 정적 메시 액터(바닥 6m×6m 이상, 높이 4m 이상)와 인스턴스 메시 컴포넌트.
from collections import Counter
big, ism = [], Counter()
for a in actors:
    for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
        m = c.get_editor_property("static_mesh"); ism[(a.get_actor_label(), m.get_name() if m else None)] += c.get_instance_count()
    c = a.get_component_by_class(u.StaticMeshComponent)
    if not c or isinstance(c, u.InstancedStaticMeshComponent): continue
    o, e = a.get_actor_bounds(False)
    if e.x > 300 and e.y > 300 and e.z > 200 and e.x < 4000 and e.y < 4000:
        d = info(a); d["mobility"] = str(c.get_editor_property("mobility")); d["comps"] = len(a.get_components_by_class(u.StaticMeshComponent)); big.append(d)
res["big"] = big
res["big_meshes"] = Counter(b["mesh"] for b in big).most_common()
res["big_tags"] = Counter(t for b in big for t in b["tags"]).most_common(40)
res["ism"] = [[k[0], k[1], v] for k, v in ism.most_common(40)]
# ST-061 조명·안개·후처리·맵 바깥 밝은 요소(초록빛 원인 조사).
def col(c):
    try: return [round(c.r, 3), round(c.g, 3), round(c.b, 3)]
    except Exception: return str(c)
light = []
for a in actors:
    for cls in (u.LightComponent, u.SkyLightComponent, u.ExponentialHeightFogComponent, u.SkyAtmosphereComponent, u.VolumetricCloudComponent):
        for c in a.get_components_by_class(cls):
            d = dict(actor=a.get_actor_label(), cls=c.get_class().get_name(), loc=[round(v) for v in (a.get_actor_location().x, a.get_actor_location().y, a.get_actor_location().z)], visible=c.is_visible())
            for k in ("intensity", "light_color", "attenuation_radius", "fog_inscattering_luminance", "fog_inscattering_color", "fog_density", "fog_height_falloff", "volumetric_fog_albedo", "volumetric_fog_emissive", "volumetric_fog", "directional_inscattering_luminance", "start_distance", "fog_max_opacity", "source_type", "lower_hemisphere_color", "volumetric_scattering_intensity", "inscattering_color_cubemap", "sky_atmosphere_ambient_contribution_color_scale"):
                try:
                    v = c.get_editor_property(k); d[k] = col(v) if hasattr(v, "r") else (v.get_name() if hasattr(v, "get_name") else (round(v, 4) if isinstance(v, float) else str(v)))
                except Exception: pass
            light.append(d)
res["lighting"] = light
pp = []
for a in actors:
    if isinstance(a, u.PostProcessVolume):
        s = a.get_editor_property("settings"); d = dict(actor=a.get_actor_label(), unbound=a.get_editor_property("unbound"))
        for k in ("scene_color_tint", "color_gain", "color_offset", "auto_exposure_bias", "vignette_intensity", "bloom_intensity", "film_toe", "color_saturation"):
            try:
                v = s.get_editor_property(k); d[k] = col(v) if hasattr(v, "r") else (str(v) if not isinstance(v, float) else round(v, 3))
            except Exception: pass
        pp.append(d)
res["postprocess"] = pp
# 맵 범위(±23650) 바깥에 있는 메시 액터와 재질.
edge = Counter()
for a in actors:
    p = a.get_actor_location()
    if max(abs(p.x), abs(p.y)) < 23000: continue
    c = a.get_component_by_class(u.StaticMeshComponent)
    if not c: continue
    m = c.get_editor_property("static_mesh")
    edge[(m.get_name() if m else None, ",".join(x.get_name() for x in c.get_materials()[:2] if x))] += 1
res["outside"] = [[k[0], k[1], v] for k, v in edge.most_common(30)]
(out / "sites.json").write_text(json.dumps(res, ensure_ascii=False, indent=1), encoding="utf-8")
u.log("MAPINSPECT kelp=%d bay=%d" % (len(kelp), len(bay)))
