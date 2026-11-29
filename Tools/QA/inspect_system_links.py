"""Collect saved-editor links without modifying assets; collection is not a quality verdict."""
from collections import Counter, deque
from datetime import datetime, timezone
import json
from pathlib import Path

import unreal as u


LEVEL = '/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
PACKAGE_LIMIT = 5000
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder = root / 'Saved/Automation/Review/Stabilization'
folder.mkdir(parents=True, exist_ok=True)
limitations = Counter()


def collect(label, call, default=None):
    try:
        return call()
    except Exception as error:
        limitations[label + ': ' + type(error).__name__ + ': ' + str(error)[:220]] += 1
        return default


def path(obj):
    return obj.get_path_name() if obj else None


def vector(value):
    return [value.x, value.y, value.z] if value is not None else None


def prop(obj, name):
    return collect('property ' + obj.get_class().get_name() + '.' + name,
                   lambda: obj.get_editor_property(name))


def actor_bounds(actor):
    bounds = collect('actor bounds', lambda: actor.get_actor_bounds(False))
    return dict(center=vector(bounds[0]), extent=vector(bounds[1])) if bounds else None


world = u.EditorLoadingAndSavingUtils.load_map(LEVEL)
assert world, 'Canonical map could not be loaded: ' + LEVEL
settings = world.get_world_settings()
override = prop(settings, 'default_game_mode')
configured_game = u.load_class(None, '/Script/mama.AbyssGameMode')
game_class = override or configured_game
game_default = u.get_default_object(game_class) if game_class else None
defaults = {}
if game_default:
    for name in ('default_pawn_class', 'player_controller_class', 'hud_class',
                 'game_state_class', 'spectator_class'):
        defaults[name] = path(prop(game_default, name))

actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
rows = []
mesh_assets = set()
class_counts = Counter()
blueprint_classes = {}
missing_materials = []
missing_meshes = []
for actor in actors:
    cls = actor.get_class()
    cls_path = path(cls)
    class_counts[cls_path] += 1
    if cls_path.endswith('_C') and cls_path.startswith('/Game/'):
        blueprint_classes[cls_path] = cls_path[:-2]
    row = dict(name=actor.get_name(), label=actor.get_actor_label(), actor_class=cls_path,
               tags=list(map(str, actor.tags)), location=vector(actor.get_actor_location()),
               scale=vector(actor.get_actor_scale3d()), rotation=str(actor.get_actor_rotation()),
               bounds=actor_bounds(actor), components=[])
    for component in actor.get_components_by_class(u.MeshComponent):
        if isinstance(component, u.StaticMeshComponent):
            kind = 'static'
            mesh = component.static_mesh
        elif isinstance(component, u.SkeletalMeshComponent):
            kind = 'skeletal'
            mesh = prop(component, 'skeletal_mesh_asset')
        else:
            continue
        materials = [path(component.get_material(i)) for i in range(component.get_num_materials())]
        null_slots = [i for i, material in enumerate(materials) if material is None]
        entry = dict(name=component.get_name(), kind=kind, mesh=path(mesh),
                     materials=materials, null_material_slots=null_slots,
                     visible=component.is_visible(),
                     world_location=vector(collect('component world location', lambda: component.get_world_location())),
                     world_scale=vector(collect('component world scale', lambda: component.get_world_scale())),
                     relative_scale=vector(prop(component, 'relative_scale3d')),
                     collision_enabled=str(component.get_collision_enabled()),
                     collision_profile=str(collect('collision profile', lambda: component.get_collision_profile_name())))
        world_bounds = collect('component world bounds', lambda: u.SystemLibrary.get_component_bounds(component))
        if world_bounds:
            entry['world_bounds'] = dict(center=vector(world_bounds[0]), extent=vector(world_bounds[1]),
                                         sphere_radius=world_bounds[2])
        if mesh:
            mesh_assets.add(path(mesh))
            bounds = collect('mesh asset bounds', lambda: mesh.get_bounds())
            if bounds:
                entry['asset_bounds'] = dict(center=vector(bounds.origin), extent=vector(bounds.box_extent))
        else:
            missing_meshes.append(dict(actor=actor.get_name(), component=component.get_name(),
                                       visible=entry['visible']))
        if null_slots:
            missing_materials.append(dict(actor=actor.get_name(), component=component.get_name(), slots=null_slots))
        if kind == 'skeletal':
            entry['skeleton'] = path(prop(mesh, 'skeleton')) if mesh else None
            entry['animation_mode'] = str(prop(component, 'animation_mode'))
            entry['animation_class'] = path(prop(component, 'anim_class'))
            instance = collect('skeletal animation instance', lambda: component.get_anim_instance())
            entry['animation_instance_class'] = path(instance.get_class()) if instance else None
        row['components'].append(entry)
    rows.append(row)

blueprints = []
for cls_path, asset_path in sorted(blueprint_classes.items())[:128]:
    blueprint = collect('placed blueprint load', lambda p=asset_path: u.load_asset(p))
    blueprints.append(dict(generated_class=cls_path, asset=asset_path,
                           parent_class=path(prop(blueprint, 'parent_class')) if blueprint else None))
if len(blueprint_classes) > 128:
    limitations['Placed blueprint parent inspection capped at 128 classes'] += 1

registry = u.AssetRegistryHelpers.get_asset_registry()
options = u.AssetRegistryDependencyOptions()
for name, value in (('include_soft_package_references', True),
                    ('include_hard_package_references', True),
                    ('include_searchable_names', False),
                    ('include_soft_management_references', False),
                    ('include_hard_management_references', False)):
    collect('dependency option ' + name, lambda n=name, v=value: options.set_editor_property(n, v))

queue = deque([LEVEL])
queued = {LEVEL}
packages = []
edges = []
missing_packages = []
while queue and len(packages) < PACKAGE_LIMIT:
    package = queue.popleft()
    assets = collect('registry assets by package', lambda p=package: registry.get_assets_by_package_name(p))
    exists = None if assets is None else bool(assets)
    if exists is False:
        missing_packages.append(package)
    dependencies = collect('registry package dependencies',
                           lambda p=package: registry.get_dependencies(p, options))
    dependencies = sorted({str(item) for item in dependencies or [] if str(item).startswith('/Game/')})
    packages.append(dict(package=package, registry_has_assets=exists, game_dependencies=dependencies))
    for dependency in dependencies:
        edges.append([package, dependency])
        if dependency not in queued:
            queued.add(dependency)
            queue.append(dependency)
if queue:
    limitations['Dependency traversal stopped at 5000 packages; closure is incomplete'] += 1

referencers = []
samples = [LEVEL] + sorted(mesh_assets | set(blueprint_classes.values()))[:29]
for asset in samples:
    package = asset.split('.')[0]
    refs = collect('registry package referencers', lambda p=package: registry.get_referencers(p, options))
    refs = sorted(set(map(str, refs or [])))
    referencers.append(dict(package=package, count=len(refs), sample=refs[:100], truncated=len(refs) > 100))

report = dict(
    collected_at=datetime.now(timezone.utc).isoformat(), project=str(root), map=LEVEL,
    scope='Saved editor world and bounded Asset Registry links; no BeginPlay or gameplay simulation',
    saved_assets=False, quality_verdict='NOT_EVALUATED',
    game_mode_override=path(override), configured_game_mode=path(configured_game),
    effective_game_mode=path(game_class), default_classes=defaults,
    actor_count=len(rows), actor_class_counts=dict(class_counts), actors=rows,
    placed_blueprints=blueprints, unique_mesh_assets=sorted(mesh_assets),
    observed_null_mesh_components=missing_meshes, observed_null_material_slots=missing_materials,
    dependency_scope='Hard and soft package references under /Game; registry-only, no bulk asset loads',
    dependency_limit=PACKAGE_LIMIT, dependency_closure_complete=not queue,
    dependency_packages=packages, dependency_edges=edges,
    registry_missing_packages=missing_packages, referencer_samples=referencers,
    limitations=[dict(detail=detail, occurrences=count) for detail, count in sorted(limitations.items())],
    unverified=['Rendered appearance, UVs, normals, deformation and collision accuracy',
                'Runtime-created actors, C++ dynamic asset strings and BeginPlay model replacements',
                'Soft references to optional assets and external plugin dependencies are not classified as defects'])
(folder / 'editor-links.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
u.log('SYSTEM_LINKS_CHECK PASS: read-only evidence collected; quality NOT_EVALUATED; actors=%d packages=%d limitations=%d'
      % (len(rows), len(packages), sum(limitations.values())))
