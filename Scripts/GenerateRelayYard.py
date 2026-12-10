"""Create VELOCITY's prototype art palette and startup level."""

from pathlib import Path

import unreal


MATERIAL_DIR = "/Game/Generated/Materials"
MAP_PACKAGE = "/Game/Maps/RelayYard"
PALETTE = {
    "Road": ((0.035, 0.047, 0.064), 0.89, 0.0, 0.0),
    "Concrete": ((0.20, 0.24, 0.28), 0.91, 0.0, 0.0),
    "Slate": ((0.048, 0.085, 0.12), 0.74, 0.14, 0.0),
    "Facade": ((0.24, 0.26, 0.26), 0.73, 0.18, 0.0),
    "Glass": ((0.025, 0.14, 0.20), 0.23, 0.42, 0.10),
    "Water": ((0.016, 0.10, 0.14), 0.26, 0.30, 0.07),
    "Leaves": ((0.075, 0.22, 0.13), 0.89, 0.0, 0.0),
    "Ivory": ((0.72, 0.77, 0.74), 0.76, 0.0, 0.0),
    "Signal": ((0.96, 0.31, 0.043), 0.62, 0.0, 0.21),
    "Ion": ((0.10, 0.82, 0.72), 0.50, 0.0, 1.6),
    "Suit": ((0.033, 0.067, 0.091), 0.52, 0.21, 0.0),
}


def create_material(asset_tools, label, color, roughness, metallic, emission):
    name = f"M_{label}"
    path = f"{MATERIAL_DIR}/{name}"
    graph = unreal.MaterialEditingLibrary
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.EditorAssetLibrary.load_asset(path)
        if not material.get_editor_property("used_with_instanced_static_meshes"):
            material.set_editor_property("used_with_instanced_static_meshes", True)
            graph.recompile_material(material)
            if not unreal.EditorAssetLibrary.save_loaded_asset(material, False):
                raise RuntimeError(f"Failed to save instancing settings for {path}")
        return

    material = asset_tools.create_asset(name, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError(f"Failed to create {path}")
    material.set_editor_property("used_with_instanced_static_meshes", True)

    tint = graph.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -350, 0)
    tint.set_editor_property("constant", unreal.LinearColor(*color, 1.0))
    graph.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)

    for index, (value, channel) in enumerate((
        (roughness, unreal.MaterialProperty.MP_ROUGHNESS),
        (metallic, unreal.MaterialProperty.MP_METALLIC),
    )):
        scalar = graph.create_material_expression(material, unreal.MaterialExpressionConstant, -350, 135 + 120 * index)
        scalar.set_editor_property("r", value)
        graph.connect_material_property(scalar, "", channel)

    if emission:
        glow = graph.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -350, 380)
        glow.set_editor_property("constant", unreal.LinearColor(*(value * emission for value in color), 1.0))
        graph.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    graph.recompile_material(material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material, False):
        raise RuntimeError(f"Failed to save {path}")


def create_level():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PACKAGE):
        if not levels.load_level(MAP_PACKAGE):
            raise RuntimeError(f"Failed to open {MAP_PACKAGE}")
    elif not levels.new_level(MAP_PACKAGE):
        raise RuntimeError(f"Failed to create {MAP_PACKAGE}")

    by_label = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def place(actor_class, label, location, rotation=unreal.Rotator()):
        if label in by_label:
            return by_label[label]
        actor = actors.spawn_actor_from_class(actor_class, unreal.Vector(*location), rotation)
        if not actor:
            raise RuntimeError(f"Failed to place {label}")
        actor.set_actor_label(label)
        return actor

    yard_class = unreal.load_class(None, "/Script/Velocity.RelayYard")
    if not yard_class:
        raise RuntimeError("Velocity editor module has not been built or loaded")
    place(yard_class, "Relay Yard", (0, 0, 0))
    place(unreal.PlayerStart, "Course Start", (100, 0, 102))
    place(unreal.SkyAtmosphere, "Harbor Atmosphere", (0, 0, 0))
    sun = place(unreal.DirectionalLight, "Harbor Sun", (0, 0, 900), unreal.Rotator(pitch=-25, yaw=-37))
    sunlight = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sunlight.set_mobility(unreal.ComponentMobility.MOVABLE)
    sunlight.set_editor_property("intensity", 5.1)
    sunlight.set_editor_property("light_color", unreal.Color(255, 212, 170))
    sunlight.set_editor_property("atmosphere_sun_light", True)
    sky = place(unreal.SkyLight, "Harbor Skylight", (0, 0, 800))
    skylight = sky.get_component_by_class(unreal.SkyLightComponent)
    skylight.set_mobility(unreal.ComponentMobility.MOVABLE)
    skylight.set_editor_property("intensity", 1.2)
    skylight.set_editor_property("real_time_capture", True)
    bounce = place(unreal.DirectionalLight, "Harbor Fill", (0, 0, 700), unreal.Rotator(pitch=-55, yaw=143))
    fill = bounce.get_component_by_class(unreal.DirectionalLightComponent)
    fill.set_mobility(unreal.ComponentMobility.MOVABLE)
    fill.set_editor_property("intensity", 1.05)
    fill.set_editor_property("cast_shadows", False)
    fill.set_editor_property("atmosphere_sun_light", False)
    fog = place(unreal.ExponentialHeightFog, "Harbor Haze", (0, 0, 0))
    haze = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    haze.set_editor_property("fog_density", 0.012)
    haze.set_editor_property("fog_height_falloff", 0.33)
    if not levels.save_current_level():
        raise RuntimeError("Failed to save the Relay Yard level")


def main():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for label, values in PALETTE.items():
        create_material(tools, label, *values)
    create_level()
    marker = Path(unreal.Paths.project_saved_dir()) / "Generated" / "RelayYard.ready"
    marker.parent.mkdir(parents=True, exist_ok=True)
    marker.write_text("Relay Yard and its palette saved.\n", encoding="utf-8")
    unreal.log("VELOCITY_BOOTSTRAP: Relay Yard saved.")


main()
