"""ST-050: 3D 월드 라벨(TextRender)용 오프라인 한글 글꼴을 만든다. run_review.py labelfont <label>.

TextRender는 런타임(합성) 글꼴을 그리지 못하므로, 시스템에 설치된 Noto Sans KR(OFL)로 필요한 글자만 텍스처에 구워 넣는다.
글자 집합은 AbyssWorld.cpp의 한국어 라벨 문자열 + ASCII에서 자동으로 모은다. 라벨을 추가하면 이 모드를 다시 실행한다.
"""
import json, re
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
source = (project / "Source/mama/Private/World/AbyssWorld.cpp").read_text(encoding="utf-8")
korean = "".join(sorted({c for s in re.findall(r'TEXT\("([^"]*)"\)', source) for c in s if "가" <= c <= "힣" or c == "·"}))
folder, name = "/Game/IntegratedCity/Presentation", "F_WorldLabelKR"
path = f"{folder}/{name}"

factory = u.TrueTypeFontFactory()
opts = factory.get_editor_property("import_options")
data = opts.get_editor_property("data")
for k, v in dict(font_name="Noto Sans KR", height=64.0, enable_antialiasing=True, enable_bold=True, chars="".join(chr(c) for c in range(32, 127)) + korean,
                 include_ascii_range=True, create_printable_only=True, texture_page_width=1024, texture_page_max_height=1024,
                 x_padding=2, y_padding=2, use_distance_field_alpha=False).items():
    data.set_editor_property(k, v)
opts.set_editor_property("data", data)
factory.set_editor_property("b_properties_configured", True) if hasattr(factory, "b_properties_configured") else None
for prop in ("properties_configured", "font_selected"):
    try: factory.set_editor_property(prop, True)
    except Exception: pass

if u.EditorAssetLibrary.does_asset_exist(path): u.EditorAssetLibrary.delete_asset(path)
font = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Font, factory)
ok = bool(font) and u.EditorAssetLibrary.save_loaded_asset(font)
info = dict(path=path, korean_chars=len(korean), cache=str(font.get_editor_property("font_cache_type")) if font else None,
            characters=len(font.get_editor_property("characters")) if font else 0, textures=0)
glyphs = [(c.get_editor_property("u_size"), c.get_editor_property("v_size"), c.get_editor_property("texture_index")) for c in (font.get_editor_property("characters") if font else [])]
info.update(nonzero_glyphs=sum(1 for g in glyphs if g[0] > 0 and g[1] > 0), pages=sorted({g[2] for g in glyphs}), textures=len({g[2] for g in glyphs}))
out = project / "Saved/Automation/Review/Korean20261209"; out.mkdir(parents=True, exist_ok=True)
(out / "label_font.json").write_text(json.dumps(info, ensure_ascii=False, indent=1), encoding="utf-8")
u.log(("LABEL_FONT PASS " if ok and info["textures"] and info["nonzero_glyphs"] >= 94 + len(korean) - 2 else "LABEL_FONT FAIL ") + json.dumps(info, ensure_ascii=False))
