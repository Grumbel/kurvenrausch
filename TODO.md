# TODO

## Current tip

### Grok: docs match the SDL3 port
- The tree already builds and runs on SDL3 (native, Windows, Android, WASM,
  R36S). Stale notes that named the previous library are gone from the
  README, the R36S launcher and notes, `nix/r36s.nix`, and the older handoff
  entries below. `SDL_GAMECONTROLLERCONFIG` stays: that is still the SDL3
  hint name.

### Grok: ui_scale on lamps, fuel, nitro, tacho
- Positions scaled but icon geometry stayed 1×. Pass scale into draw_lamps,
  draw_fuel, draw_nitro, draw_tacho. Nitro cans slightly larger at base size.

### Grok: fix demo-track corniche name clash
- Spain segment reused `const int corniche` already used for France's
  cliff road in `build_demo_track`. Rename Spain's to `costa`.

### Grok: Spain Costa del Sol zone
- New zone SPAIN / COSTA DEL SOL (Decor::Andalusia): white houses, palms,
  limestone cliffs inland and rail over the Mediterranean.
- Demo: corniche after Tuscany. Grand Tour: MALAGA → coastal cliffs → MARBELLA.

### Grok: roadside speed limits, curve chevrons, Autobahn rails
- New scenery: SpeedLimit (50/80/100/120 via variant), CurveLeft, CurveRight.
- Auto-place chevrons (and 80 km/h) before medium/hard bends on both tracks.
- Autobahn routes get guardrails both sides and a 120 km/h plate at entry.

### Grok: redraw scene after video switch under pause
- Switching Software/GLES or HD/SD while paused left a black screen until
  resume: pause reuses the last GLES FBO, which was empty after invalidate.
- `scene_dirty_` forces one full scene render even while paused.

### Grok: softer GLES mountain face transition
- Mid-ridge lit/shade crease was still harsh. Wider slope span, neighbour
  light average, reduced mid-tone contrast; continuous snow lit/shade;
  wider snow altitude smoothstep; 10 vertical bands.

### Grok: GLES mountains smooth-shaded (no strip seams)
- Strip lighting used one average light per column → vertical seams. Now
  each edge keeps its own slope light so shared edges match.
- Colour is continuous: lit/shade + soft snow (smoothstep, no Bayer) +
  altitude haze, evaluated per vertex.
- 8 vertical bands so the snow line and haze stay accurate under Gouraud;
  finer horizontal step (width/200).

### Grok: GLES snowcap vertical haze + soft edge
- Flat solid snow/rock quads lacked software's altitude fog and Bayer edge.
- `push_solid_quad_vcol` for per-vertex colours; ridge faces fog by screen
  altitude (haze formula matches Background::render). Snow bottoms blend
  toward rock; a short feather band softens the snow line.

### Grok: GLES forecourt kerb outline
- Software draws a thin `theme.rumble[0]` strip at the outer edge of each
  lot's paving. GLES only filled the paving; add the same kerb band.

### Grok: GLES mountain snowcap altitude split
- Ridge snow used `min(top, snow_y)` for the snow/rock boundary. Screen Y
  grows downward, so that zeroed the snow face whenever the peak sat above
  the snow line. Use `max(top, snow_y)` so snow is peak→snow_line and rock
  is snow_line→horizon (matches software per-pixel altitude test).

### Grok: Esc opens the pause menu; Quit is menu-only
- Esc while driving always pauses (native and web); it no longer exits the
  process. Leave via PAUSED → QUIT. QUIT stays omitted on Emscripten/WASM.

### Grok: indicator and headlight lamps always on the HUD
- Turn-signal arrows and the headlight icon were drawn only while lit. They
  are always present now; off state uses a dim grey so the slots stay visible.

### Grok: stars scroll with the sky
- Stars were seeded to fixed screen columns. They now live on the sky-layer
  period and scroll with `sky_bend_offset()` (road bends only, no cloud wind
  drift), software and GLES; denser field (280) so a 320-wide view stays full.

### Grok: spare can, tunnel walls, mountain shade, UI scale
- Spare can: no longer a fixed 0.15 tank. Sized from distance to the next
  gas station (conservative cruise load + margin), clamped to 0.20 .. 0.55.
- Tunnel walls: kerb/tile colours were near-white (`0xe0…` / `0xc4…`);
  darkened to mid-grey concrete in `make_tunnel_wall` and the GLES bands.
- Mountains: dropped high-frequency profile waves (23/41 cycles) that broke
  slope lighting into tiny segments; slope window ±32 (was ±6), gentler gain.
  Same slope fix on the GLES ridge path.
- UI scale: independent of RESOLUTION (HD/SD). Default 1× = same size as SD
  even in HD. VIDEO menu choice 1× / 2× / 3×; saved as `ui_scale` in choices.
  Menu layout and HUD both use it (no longer height/240).

### Claude: lightbar, train sound, advance signs, the garage
- The player car's layers (dirt, people, movie parts, lightbar) were drawn
  under the body (far-to-near order, layers had *farther* z): the
  ambulance's lightbar never lit and dirt never showed. Fixed in render().
- Trains: diesel + rail roar + bogie clacks + three-note horn
  (SynthParams::train, train_horn, train_clack); horn pattern in
  train_horn_on(). The horn shares its pitch range with the engine, so it
  is not prominent at full revs; tune by ear on hardware.
- Advance signs: Scenery::AdvanceSign + RoadsideObject::variant
  (advance_sign_variant(lot, distance)); 500/400/300 m and 200/100 m,
  placed in TrackBuilder::forecourt_lot via free_for_sign(). 3 Grand Tour
  lots walled in by cliff + rail get none; idea: mount signs on the rail.
- Garage: Lot::Garage at the end of both tracks; owned cars in
  Game::owned_cars_ / Choices::garage; a car counts as owned when driven
  off a lot (visit_lot) or found (movie cars).
- Sanitizer recipe changes: SDL_VIDEODRIVER=dummy no longer starts the game
  (the GL present path needs a GL window); use xvfb-run. Sanitizer builds
  need LD_LIBRARY_PATH with SDL3's library, and for GL also libglvnd's lib and
  /run/opengl-driver/lib. TSan then reports races inside Mesa llvmpipe
  (GL calls vs its worker threads), none in the game or synth.

### Claude: pause menu reorganised, rebindable controls
- Generic menu engine in menu.hpp/.cpp: MenuPage (items: Action, Submenu,
  Choice, Slider, Binding, Heading, Info), MenuView (selection, scroll with a
  row of context, binding slot), menu_layout() (panel sized to its content,
  centred, scales with the framebuffer height so HD menus are not tiny,
  scrolls with a scroll bar when the page is longer than fits), click/hover
  hit tests. draw_menu() in hud.cpp draws any page. PauseMenu, OptionsMenu,
  VideoMenu, AudioMenu, DebugMenu and menu_tap/options_tap are gone.
- The pages are built from game state in src/game_menu.cpp (the tree is in
  its header comment); Game keeps a page stack and a MenuView per page.
  Every change is saved at once (save_choices).
- Moved: PRESENT to DEBUG; HUD / mirror / map to VIDEO (map is one choice:
  zoomed / whole lap / off, map_zoomed now saved); camera view to GAMEPLAY;
  track / start in / time / weather / traffic to RACE SETUP (START RACE
  applies track and place). Fullscreen is an action (ENTER/LEAVE).
- New: renderer choice in VIDEO, rumble on/off, EXTRAS (WATCH DEMO, DEMO
  TEXT on/off, DEMO WHEN IDLE never/1/2/5 min, LAP RECORDS top ten per
  track), KEYBOARD / GAMEPAD binding pages.
- bindings.hpp: Action, Bindings (two key scancodes and two pad inputs per
  action; a pad input is a button or an axis direction), defaults equal the
  old hard-wired controls plus B = radio previous. Saved as `key_<id> a b`
  / `pad_<id> a b` in choices. Fixed, not bindable: Esc, F8, F11,
  Alt+Enter, pad Start; menu navigation (arrows, Enter/Space, Esc/Backspace,
  Delete = clear, PgUp/PgDn, D-pad, A/B/X, shoulders, left stick) also
  follows the bound driving keys on the keyboard.
- Input: capture mode for rebinding (captured_key / captured_pad; Esc,
  Start or a click cancel; 8 s timeout), mouse (hover selects, click acts,
  wheel scrolls, right click backs; cursor only shown while paused), menu
  auto-repeat for held pad directions, `any_held`.
- Attract bug fixed: started from the menu, the attract mode only listens
  for input once everything held has been released (attract_armed_); before,
  a held A (= throttle) ended it at once.
- `--menu PAGE` renders a page headless (implies --pause).
- Font: , ; + = ( ) [ ] ? & _ % # * ` \ added.
- Verified: warning-free, unit tests (all new ones pass), ASan+UBSan on
  every page and a 9000-step lap, live run under Xvfb + xdotool (attract
  with Enter held, rebinding saved, mouse hover/click/wheel/right click).
- Pre-existing, not fixed: test_daylight fails on
  `at_daytime(look, midnight).stars == 1.f && … sun_amount == 0.f` (fails
  on 5488aab too).
- Not tried on a real pad / R36S: the binding capture of triggers and
  sticks, D-pad repeat speed (repeat_delay_ms / repeat_every_ms in input.cpp).

### Claude: lights are marked, not told by colour
- A light pixel has alpha `glow_alpha` (0xfe, types.hpp `glowing()` /
  `is_glowing()`), set where the sprite is painted. The 28-colour emissive
  table (is_emissive_argb, the GLES (r,g)→b LUT) is gone.
- Software: apply_daylight skips glowing pixels; blit_scaled keeps the mark
  and fogs lights at 0.18× (as before); FbCanvas::blit and apply_dirt keep it.
- GLES: textures carry the mark; the scene FBO uses scene_blend()
  (BlendFuncSeparate …, ONE, ZERO) so albedo alpha keeps it; k_frag fogs
  lights 0.18× (replaces the "bright texels skip fog" rule); the compose keeps
  pixels with albedo alpha 254. Translucent effects in the scene must stay
  below 254/255 alpha (snow streaks capped at 0.99).
- New lights must use glowing(...) when painted. Accidental glows are gone
  (white van roofs, clouds, guardrail lips, HOSPITAL… only where marked);
  far street-lamp heads and the whole moon disc now glow in both renderers.
  The vans' and clouds' 0xfcfcfc palette workaround is reverted.


### Claude: (almost) everything over the scene on the GPU
- `Canvas` (include/canvas.hpp): HUD, menus, FPS overlay, particles, nitro
  flame, cockpit, mirror housing/sheen, touch overlay (headless) draw through
  it. `FbCanvas` → Framebuffer (software path, output unchanged except the
  zoomed mini map ±1px and the menu dim ±1); `DrawList` → GPU quads (CPU
  clip, same-colour span merging, glyph atlas `font_atlas::make()` whose
  white cell serves solid fills, dither discs done per pixel in k_ui_frag).
- GLES: `scene_list_` drawn in the sprite pass (layer 0 under the weather at
  sprite_z, layer 1 cockpit + mirror housing at player_z), `hud_list_` drawn
  straight onto the picture in Display::present_gles_scene (draw_over hook).
  The per-frame CPU HUD buffer, its bbox scan and texture upload are gone.
  Lightning flash now also shows on GLES.
- Mirror: `mirror_gles_` (second GlesRenderer, own small FBOs, shares the
  texture cache/atlas via `share_textures`) renders the view behind;
  `set_backdrop_view(zoom, mirror)` gives the backdrop the mirror view.
  frame_stats phase `g-mirror` absorbs the mirror's inner phases.
- Mini map track is a cached bitmap (hud.cpp `minimap_layer`) for both paths.
- Rain/snow streaks: one quad each with an alpha gradient.
- Still CPU on the GLES path: sprite construction only (dirt/lightbar
  layers, movie-car overlay re-upload). The software Framebuffer stays for
  the software renderer and headless screenshots.
- Not measured on the R36S yet: puddle FPS drop (spray/dust went through the
  CPU HUD buffer; now GPU) — check with the FPS overlay.
- Known software-side oddity left alone: the software mirror is darkened
  twice at night (render_mirror applies night, then the whole picture does).


### Claude: fill counter, stars behind ridges, white highlights
- frame_stats counts pixels each GLES draw covers per phase; overlay and
  console show it as screens filled ("g-spr 1.2ms 3.4x"). The console line
  (FPS overlay on) now also prints in attract mode; GLES screenshots print it.
- Night FPS drops at cliffs on R36S are not explained yet: locally the cliff
  frames fill ≤ ~6 screens, but the US canyon/coast roads emit 3–4× the solid
  vertices (18–23k) and ~10× the g-road CPU time of a plain road. Need the
  R36S overlay with KURVENRAUSCH_GPU_SYNC=1 at a slow cliff spot to decide.
- The headlight cone ends in a hard line at the crest in both renderers:
  every pixel of a row is lit for the road depth of that row, so cliff faces
  and scenery above the crest only get the faint "air" glow. Fixing it means
  lighting sprites by their own depth (a design change for both paths).


### Claude: GLES night lighting = software formulas, cheaper compose
- Light pass evaluates street_lights() / headlight_beam() per pixel
  (k_light_frag). Per-row data (ground depth, road centre, beam centre /
  half width / strength) goes to the GPU in a small RGBA texture as 24-bit
  fixed point (`rows_tex_`, 8 lanes × height). Needs highp in fragment
  shaders (Mali-G31 has it); with only mediump the decode would break.
- Lightmap blends lights in software order: RGB = tinted day share, A = night
  share (BlendFuncSeparate). Compose: albedo × (day_scale·A + RGB).
- Ground vs sprite vs player car comes from the scene depth buffer, shared
  with light_fbo_: road never writes depth, sprites write sprite_z, player
  layers player_z; lamps test GL_LESS at lamp_z (ground only), the headlight
  at beam_z (all but the player's car) — same as the software ground check
  and car mask. The full-screen ground copy pass is gone.
- Emissive test in compose: one lookup in a 256×256 (r,g) → blue table built
  from `emissive_colors()` instead of a 28-iteration texture-fetch loop per
  pixel (likely the main R36S night cost; not yet measured on device).
- Debug tools: `--screenshot … --renderer gles` renders via GLES (hidden
  window, needs a display / xvfb-run) for side-by-side comparison;
  `KURVENRAUSCH_GPU_SYNC=1` glFinish-es at phase boundaries so the FPS
  overlay (`g-light`, `g-comp`, …) shows real GPU cost per phase.
- Next on R36S: run night with FPS overlay + KURVENRAUSCH_GPU_SYNC=1 and
  check which phase dominates. If g-comp is still big, fold the compose into
  Display::present_gles_scene (saves one full-screen pass + FBO switch).
- Remaining GLES vs software differences seen in comparisons (not the light
  pass): the HUD layer (mirror, spray/dust particles, sparks, nitro flame,
  cockpit dashboard) is drawn into fb_ and not darkened at night in GLES;
  far street-lamp heads stay lit in GLES (fog skips bright texels) but turn
  dark in software (fogged colour no longer matches the emissive table).
- Pre-existing test failures on master: test_daylight stars check
  (tests.cpp `at_daytime(look, midnight).stars == 1`) and man page missing
  `--sprites`.


### Grok: one textured quad per light source
- Lamps: radial falloff sprite (one quad). Headlight: one cone trapezoid
  with 2D lateral×distance falloff texture. No per-row strips.


### Grok: night light strips step 2 on HD
- Per-pixel-row strips × every lamp was too much geometry on R36S night
  (20–30 fps). Step 2 when height≥300; still linear-filtered smooth.


### Grok: -Wno-psabi for GCC pair ABI notes
- C++17 std::pair notes on aarch64 are ABI chatter; not fixed by C++20.


### Grok: smooth GPU headlight + lamp falloff (no rings)
- Headlight: 1D linear-filtered texture with software lateral shape, one
  textured strip per row (vertex colour = distance falloff).
- Lamps: per-row strips, strength (1-dz²/R²)² × texture (1-across²)² =
  software street_lights formula.


### Grok: PortMaster conf next to binary when env unset
- Direct ./kurvenrausch left XDG/KURVEN unset → $HOME/.local/state. Prefer
  SDL_GetBasePath()/conf when under …/ports/… or conf already exists there.


### Grok: state-dir diagnostics on startup
- Store::diagnose() logs env, resolved path, mkdir, write/rename probe, and
  whether choices exists. save_choices logs rename errors explicitly.


### Grok: GPU night again (R36S G-NIGHT was 30ms)
- CPU ReadPixels + software lights was the cost. Night uses FBO lightmap +
  compose again. Lamp pools: one radial-falloff textured quad each (no rings).


### Grok: format_choices actually writes dbg_* / scene
- save_choices set the fields but format_choices never emitted them, so the
  file never stored HUD/FPS/etc. Fixed.


### Grok: F8 atlas rebuild + persist debug/scene settings
- invalidate() left atlas_ready_ true with dead GL names → 160 draws after
  software↔GLES. Now clears atlas_pages_/atlas_ready_.
- Choices saves scene backend + debug toggles (hud/mirror/map/headlights/
  weather FX/fps); loaded on init; F8 and DEBUG menu write them.


### Grok: player headlight stays on beam.center
- Following row_center_x put the cone beside the car. Player is screen-centred;
  headlight is camera-relative. row_center_x remains for traffic lamp pools only.


### Grok: declare row_center_x_ member
- Accessor was added without the private vector — compile fix.


### Grok: multi-page sprite atlas
- Overflow no longer uses solo textures per sprite. Extra 4096² atlas pages
  hold the rest so every static vehicle stays on an atlas texture.


### Grok: stable player car layer order
- Equal-z player layers were reordered by std::sort. Use stable_sort and
  micro z offsets (body → dirt → people → movie → lightbar).


### Grok: lock light pools to vehicles (perspective + road centre)
- Pools used a fixed screen X from the car's depth, so on other rows they
  slid toward the vanishing point. Now each lamp stores a world lateral
  offset from the road centre; each row reprojects with row_center_x.
- Headlight cone also follows row road centre through bends (aim still steers).


### Grok: restore pixel-perfect GLES night (software light stack)
- FBO ring lightmap produced harsh banded headlights/pools vs software.
- Night again: ReadPixels ground + day albedo, then the same
  apply_daylight / street_lights / headlight_beam as software, upload.
- Matches the earlier working 91f4066 approach (GPU rings were the regression).


### Grok: fix headlight mask after player layering
- Software headlight beam still masked the car silhouette with `car.w/h`
  after the composite was removed; use `body` instead.


### Grok: tunnel mouth scale + soft night lamp pools
- Mouth clip used `track.road_width` (unscaled) so on narrow roads (Japan
  road_scale 0.75) the aperture was wider than the walls — see-through past
  the rock. Clip is now `mouth.w * tunnel_half_width` (local half-width).
- TunnelPortal sprite width scaled so the opening matches
  `2 * tunnel_half_width * half_width` (was fixed 16000 wu).
- Lamp / headlight lightmap pools: 12 fine rings with continuous falloff
  instead of 4 coarse steps (banding in the multiply compose).


### Grok: player car as layered sprites (no per-frame composite)
- Body, dirt overlay, occupants, lightbar are separate fixed RoadSprites
  sharing the same screen rect / crash pose.
- Dirt: quantised mud/oil overlay cache (`SpriteSheet::dirt_layer`).
- Lightbar: cached transparent overlay (`lightbar_layer`).
- Movie-car animated bits still a small dynamic overlay (scanner/time/interceptor).
- GLES uses `RoadSprite::dynamic` only for that movie overlay re-upload.
- Removed `player_bitmap_` full composite.


### Grok: GLES atlas vehicles — one textured batch for cars
- Sprite atlas now packs traffic vehicles (all kinds/styles/signal/brake/tread
  rear+front), animals, pedestrians, trains, ramp trucks, crossing signs
  alongside scenery/cliffs.
- `set_textured` no longer flushes per car; traffic + scenery share atlas_tex_.
- Player car stays dynamic (`texture_for(..., true)`) — dirt/people/lightbar.
- Atlas shelf raised to 4096 so the larger pack fits (was scenery-only 2048).


### Grok: GLES mountains — fewer wider slanted ridge quads
- Keep continuous slanted tops (height profile between samples) but sample
  at step ≈ width/100 instead of every pixel. ~100 quads/layer instead of
  width_ solid quads; silhouette still smooth. Snow/rock split unchanged.


### Grok: GLES mountains as continuous ridge quads
- Replaced vertical step columns with 1px-wide quads along the height profile
  (slanted tops). Snow/rock split preserved.


### Grok: fix CPU clip warping road corners
- push_trap: y-edge interpolate only; no X clamp into clip box.
- solid/tint quads: AABB reject only (no corner clamp).


### Grok: restore night lamp quality
- Reverted HD 2px/3-ring lamp thinning; full 1px × 4-ring falloff again.
- clear_draw_clip before night pass; atlas white texel at corner (not 0,0).


### Grok: cut draw calls (rails in atlas batch) + HUD dirty upload
- Rails/tunnel solids in the sprite pass use atlas white texel → one textured
  batch with scenery (was flush-per-slice → ~90 draws).
- Present: upload only non-zero alpha bbox; GPU-clear HUD tex via FBO.


### Grok: frame_stats profiler (FPS overlay)
- VIDEO → FPS: shows frame ms, draws, solid/tex verts, slices/sprites/lamps,
  and top phase times (sim, g-sky, g-road, g-spr, g-night, hud, present).
- Console every ~60 frames when FPS is on.


### Grok: present path — no CPU HUD swizzle; cache overlays; pause FBO reuse
- GLES present: upload ARGB as RGBA, shader swaps R/B (was full-buffer loop).
- Overlay bitmaps: cache GL textures by px.data(); no Gen/Delete per frame.
- Pause: skip gles_.render(), keep last scene FBO under the menu.


### Grok: menu dim was the 45fps stall
- Not font draw calls — full-screen blend_pixel (W×H float blends) every
  frame. Replaced with fill (GLES transparent HUD) or integer row blend.


### Grok: GLES draw-call batching (CPU clip)
- Road + sprites: per-slice GL scissor caused a flush every hill. Clip is
  applied in push_trap / push_quad / push_solid_quad instead so the solid
  and atlas batches survive the whole pass.
- Night lamp pools: 2px row stride + 3 rings in HD (was 1px × 4).


### Grok: GLES menus + R36S conf path
- Pause/options keep the GLES scene under the UI (no software backdrop).
- State dir: $KURVENRAUSCH_STATE_DIR, or XDG_STATE_HOME when it is already
  …/conf (PortMaster), else $XDG_STATE_HOME/kurvenrausch. Launcher mkdir -p
  conf and exports both vars → /roms/ports/kurvenrausch/conf.


### Grok: flush textured on scissor change
- Sprite scissor coalescing called flush_solid() only; that no-ops when
  solid_ is empty, so textured quads kept batching across clip rects and
  drew through nearer road. Flush textured before every scissor change.


### Grok: GLES road strip seam fix
- 1px horizontal gaps between segments: GPU edges + sub-pixel spans.
- Software fill_trapezoid forces ≥1 row; GLES now expands each strip by
  ½px and never thinner than 1px so neighbours always overlap.


### Grok: fix sprite atlas UVs
- Atlas UVs used a V flip that did not match TexSubImage(y), so samples
  hit the wrong cells (wrong scenery everywhere). UVs are now x/W, y/H
  matching the upload origin; overflow pack is skipped instead of clipping.


### Grok: GLES night is pure RTT (no ReadPixels)
- Ground mask: fullscreen copy of color_tex_ → ground_tex_ after road.
- Lightmap FBO: additive mix-to-day factors (lamps + headlight).
- Compose FBO: day_scale (same as apply_daylight), emissive LUT (same
  colours as is_emissive_argb), ground equality, mix toward albedo under lamps.


### Grok: restore visual parity + sprite atlas
- Reverted far-rail LOD and beyond-fog skips (looked wrong).
- Night: software-equivalent path again when dark/headlight only (day still
  skips ReadPixels). Approximate GPU composite was messy.
- Sprite atlas: pack scenery + cliffs into one GL texture; quads use atlas UVs
  so same-kind draws share one bind (with existing texture batching).


### Grok: GLES coastal rails / beyond less chatty
- Sprite-pass scissor now coalesces like the road pass (no flush per slice).
- Far guardrails: bars only; lip + posts only when on-screen height is readable.
- Beyond water/rock strips skipped when fog has already erased them.


### Grok: GLES GPU night (no ReadPixels)
- Dropped CPU night (ReadPixels → apply_daylight / street_lights / upload).
- Passes: full-bright albedo FBO → lightmap FBO (ambient clear + additive
  lamp pools / headlight) → compose FBO (albedo × lightmap, bright emissives
  kept via luminance soft-threshold). Present `night_tex_` when applied.


### Grok: GLES day path — no ReadPixels; coalesce scissor
- CPU night was keyed on `!lamps_.empty()`, but vehicle head/tail lamps are
  collected every frame → two full FBO ReadPixels even at noon. Gate is now
  `light.level < 0.999 || headlight` only; ground snapshot skipped in day.
- Road pass keeps the solid batch across consecutive slices that share the
  same scissor rect (fewer BufferData/DrawArrays on long flat runs).


### Grok: GLES textured draw batching
- No texture atlas yet: one GL texture per `Bitmap` (keyed by `px.data()`).
- Was one `DrawArrays` per sprite (`flush_textured` after every quad).
- Now `set_textured` keeps a batch for the active texture; flush on texture
  change, before solids, or at pass end. Same-kind scenery/cliffs coalesce.


### Grok: R36S GLES without system GLES headers
- `SDL_opengles2.h` includes `GLES2/gl2platform.h`, missing from the ArkOS
  eoan sysroot. For `KURVEN_OPENGLES2` skip that include: entry points still
  come from `SDL_GL_GetProcAddress`, shaders/context from `KURVEN_GLES`.


### Grok: drop unused tunnel xa_in/xb_in
- GLES tunnel wall loop declared road-edge coords never used (outer bulk
  only). Removed to silence -Wunused-variable under -Wall.


### Grok: R36S GLES2 present path (ArkOS / Mali)
- R36S is aarch64 Linux, so the build used desktop GL 2.1 COMPATIBILITY and
  fell back to SDL when the Mali driver refused the context.
- `ENABLE_OPENGLES2` CMake option → `KURVEN_OPENGLES2=1`: ES 2.0 profile,
  GLES shaders, no desktop `OpenGL::GL` link. `nix/r36s.nix` turns it on.
- `SDL_HINT_OPENGL_ES_DRIVER=1` before window creation (SuperTux Origins /
  ArkOS pattern) so SDL picks the EGL/GLES path on Mali.


### Grok: sky haze only at horizon
- GLES sky: pure sky_top at zenith; horizon blends sky_horizon → atmosphere_air by theme.haze.
- Clouds: tint only (no distance fog), matching software.


### Grok: tunnel walls sealed + collision
- Walls at `tunnel_half_width` with opaque bulk outside so nothing shows past.
- Mouth draws side+header fill for way_in and way_out.
- `barrier_limit` treats tunnel segments as solid walls.


### Grok: GLES sun/moon soft discs
- Soft radial discs + glow/halo; placement matches Background::body_screen.
- Moon left-shaded limb; visibility matches software (stars or low sun).


### Grok: smooth GLES sky + snow caps only on peaks
- Sky is one vertex-colour gradient (GPU smooth) instead of flat bands.
- Mountain snow only above `snow_line` altitude, not the whole column.


### Grok: tunnel walls as continuous solid bands
- GLES tunnel sides are segment-spanning quads (kerb/tile/upper), like rails,
  not single-depth billboard columns.


### Grok: GLES scenery parity (markings, sky, stars, patches, snow, windows)
- Dashed lane width matches software (`road_w / max(32, 8*lanes)`).
- Sky uses 16 bands; stars drawn as exact emissives (no fog).
- Oil/water patches use multi-band sheen/mirror like software.
- Mountain ridges get snow above `theme.snow_line`.
- Fragment shader skips fog on bright texels so building windows survive night.


### Grok: cliff billboard pop-in (software + GLES)
- Subsample stride was 3 when far and 2 when near. Those sets are not nested:
  indices ≡ 3 (mod 6) drew far away and vanished a few segments ahead of the
  car. Now nested power-of-two strides (far=4, near=2) so the near set is a
  strict superset of the far set. GLES also keeps the run-end exception and
  matches software height (`max(h1, h2*0.5)`).

### Grok: GLES water / oil patches
- Patches were drawn *under* the road surface trap, so they never showed.
  Moved after the road + markings (like software). Oil keeps the iridescent
  sheen bands; water uses a cooler blue mid-band + sparse glints (no sky
  mirror — software's mirror was weak on solid traps anyway).
  (Upstream scenery-parity added multi-band patches but still before the road
  trap; this move is what makes them visible.)

### Grok: GLES crash car rotation
- Fixed sprites honour `RoadSprite::angle` via `push_quad_rotated` (matches
  software `blit_rotated` during crash tumble).


### Grok: mirror night, F8 GLES↔software, vehicle lamp depth
- Mirror glass runs apply_daylight + street_lights (GLES skips main-view night).
- F8 toggles Software ↔ Gles only (not Auto).
- Vehicle head/tail pools use interpolated cam_z (row_depth units).


### Grok: pixel-perfect night via software light functions
- GLES draws full-bright albedo (road → ground snapshot → sprites → weather).
- `apply_daylight` / `street_lights` / `headlight_beam` run on a CPU copy of the
  FBO (same code as software), then upload back. Ground mask matches software.


### Grok: night lights via albedo × lightmap
- Scene draws at full day colours into the color FBO.
- Lightmap FBO cleared to ambient, additive circular lamp/headlight headroom.
- Multiply (`GL_DST_COLOR, GL_ZERO`) so result matches software's mix-back under
  lamps without painting solid sodium ovals.


### Grok: softer GLES night lights (no solid sodium ovals)
- Software mixes pre-night ground back in; solid SRC_ALPHA additive yellow ovals
  could not match. Use GL_ONE,GL_ONE multi-ring circular falloff with a small
  warm lift so road texture stays visible.


### Grok: night lamp pools and headlight additive fix
- Lamp pools used full `reach` width (horizontal bars) instead of software's
  circular `sqrt(reach²−dz²)`. Fixed geometry + additive rgb/alpha packing.
- Headlight cone now uses SRC_ALPHA, ONE with the same packing.


### Grok: dynamic GLES upload for player composite (no pixel hash)
- Scenery stays cached by `px.data()` (immutable).
- Fixed sprites call `texture_for(bmp, true)` → TexSubImage2D each frame.
- Sub-pixel road trapezoids force a midline row to avoid 1px seams.


### Grok: GLES tunnel side walls as solid bands
- Software blits `tunnel_wall` columns at the road edge; GLES had none.
- Same placement (far→near sprite pass), solid kerb/tile/upper bands matching
  `make_tunnel_wall` colours — same idea as guardrail solid quads, no texture.


### Grok: GLES player car texture updates at dealers
- Texture cache keyed only by `px.data()`; `player_bitmap_` is reused in place so
  changing car (or dirt/lightbar/tread) kept the old GL texture. Cache now stores
  a content fingerprint and re-uploads via TexSubImage2D when pixels change.


### Grok: GLES guard rails match software bands
- Removed thin segment-pass rail straps. Rails drawn far→near with sprites using
  `edge_height`, filled lower (0.20–0.42) / upper (0.60–0.95) bars, top lip, and
  near-end posts via `push_solid_quad` (same structure as `RoadRenderer::draw_edge`).


### Grok: F8 one-shot + GLES sprite atmosphere fog
- `Input::poll` never cleared `toggle_renderer`, so F8 stayed true and cycled every frame.
- Textured GLES sprites used multiply-by-fogged-white (wrong); fragment shader now
  `mix(tex * daylight, fog_air * daylight, fog_amount)` like software `blit_scaled`.


### Grok: --renderer actually applied in main
-  was written but never used; call  before init.

### Grok: SceneBackend enum in display.hpp (build fix)
- `enum class SceneBackend` and helpers were only in `display.cpp`; declare
  them in `display.hpp` so `game.hpp` / `main.cpp` compile.

### Grok: GLES orientation, minimap alpha, scene backend
- `present_gles_scene` samples the scene FBO with V=1 at the top (was using the
  CPU-texture UV flip and drawing the world upside down). HUD still uses the
  upload flip.
- `Framebuffer::blend_pixel` composites destination alpha so the minimap's
  translucent shadow works over a transparent HUD buffer on the GLES path.
- `GlesRenderer::invalidate` + `Game::apply_scene_backend` rebuild scene GL
  objects after present/context rebuild (resize, video PRESENT change) — fixes
  broken world after pause-menu present switches and framebuffer resizes.
- Mountain/hill ridges use the software slope lighting (`0.5 - slope*0.08`).
- `--renderer auto|software|gles` and **F8** cycle the scene backend (independent
  of present path). Pause menus still use full software road under the UI.


### Grok: GLES tunnel occlusion + edge/rail parity
- Projection loop now updates tunnel `ceiling` / `mouth_left` / `mouth_right` like
  software `RoadRenderer`, so farther slices clip to the portal.
- `draw_segment`: alternating tunnel wall tones, ceiling lamps every 6 segments,
  ground beyond rail/cliff (`beyond` / `rock`), way-out mouth side walls,
  `seg.rails` railway crossing (sleepers + steel).
- `glScissor` on road segments and sprites for tunnel-mouth / nearer-road clip
  (GL origin bottom-left; y converted from top-down screen space).
- Stale "Still incomplete vs software" bullet for beams/backdrop/weather/HUD
  removed; remaining gaps are intentional approximations (rail mesh detail,
  oil sheen bands, full-frame `apply_daylight`).


### Grok: GLES lamp pools, finer rails, GPU weather
- Street-lamp / head / tail pools on GLES via `draw_lamp_pools` (row_depth
  discs, additive blend); lamps collected while planting StreetLamp scenery
  and lit vehicles, matching software `street_lights`.
- Guard rails redrawn as posts + upper/lower bars with top highlight (no
  longer two solid straps).
- Weather rain/snow drawn into the scene FBO (`draw_weather`); software
  `Weather::render` skipped when the GLES path owns the frame. Particle
  data exposed read-only from `Weather` for the GPU path.
- Build fix: define `GL_ONE_` for additive pools; repair init log string
  literals that had raw newlines (broke compile). Verified: Debug build
  links; unit/man failures on tip are pre-existing (stars daytime check,
  man `--sprites`).



### Grok: GLES forks, forecourts, headlight cone
- Other-route road surface + rumble at forks; forecourt paving; other-route
  scenery. Headlight cone drawn in the FBO from row_depth when lights on.


### Grok: GLES clouds, sun/moon, rails, patches
- Stars, sun disc, moon disc, and cloud billboards in the GLES backdrop.
- Simplified guard rails and oil/water patches on the GLES road.


### Grok: GLES backdrop, markings, overlay
- Sky gradient + mountain/hill ridge columns from Background profiles.
- US / lane road markings on the GLES road.
- present_gles_scene draws touch overlay items (same as present_gl).


### Grok: GLES FBO + HUD composite
- GlesRenderer draws into an internal RGBA FBO at framebuffer resolution.
- `Display::present_gles_scene` letterboxes that texture, then blends the
  software buffer (HUD / cockpit / particles on a cleared transparent FB)
  on top and swaps. Software RoadRenderer still for headless / menus / no GL.


### Grok: GLES2 scene renderer (primary window path)
- `GlesRenderer` draws road trapezoids + textured sprites via GLES2/desktop GL.
- Sprite **construction** stays CPU (`SpriteSheet`); bitmaps upload to textures.
- Window path prefers GL present + GLES scene; software `RoadRenderer` remains
  for headless screenshots and when GL init fails / pause menus.
- GLES parity vs software (post tunnel/edge pass): rail mesh still approximate;
  oil/water sheen simplified; night is vertex daylight + lamp pools (no full-frame
  `apply_daylight` / `street_lights` post-process).


### Grok: fog on all non-lamp sprite pixels
- blit_scaled used a red-channel heuristic that treated red car bodies as
  lamps and skipped fog. Now only exact emissive ARGB colours (shared
  is_emissive_argb) keep through fog.


### Grok: three more radio tracks
- COAST RUN (128, bright major), ALPINE PASS (104, minor), NEON STRIP (120,
  city). Dial has six songs then off.


### Grok: dimmer cities; stars vs light pollution
- lit_by city lift 0.55 → 0.32; SF/Vegas night_glow lowered. Stars scale with
  (1 − night_glow)² so cities hide them and open country keeps a full sky.


### Grok: darker rural night; headlight cone in fog
- night_level 0.22 → 0.08; default night_glow 0.05; cities still lift via
  lit_by (0.55×). Headlight beam extends above the road horizon into air/fog
  so the cone is not flat-topped in FOGGY.


### Grok: dealer not a free fill-up
- change_car() no longer resets the tank. Switching cars at a dealer (or
  hospital ambulance / movie become) keeps the current fuel; only gas
  stations refuel. Car still comes clean (dirt cleared).


### Grok: tail lights in fog/night; night aerial fog
- blit_scaled keeps lamp pixels through fog (~18% fog) so tails/brakes stay
  visible and remain emissive for night. Brighter default tail colours;
  stronger/wider Tail ground glow. At night fog_density rises and fog_air
  darkens so distance fades into darker air.


### Grok: fog air match (backdrop vs sprites)
- FOGGY white-out used look_at fog for the backdrop but zone track.look for
  sprite fog → colour mismatch. RoadView.fog_air carries atmosphere_air(look)
  for the whole pass. Extreme fog uses pure theme.fog as air.


### Grok: white-out FOGGY, no backdrop
- FOGGY density ≥ 200. When haze ≥ 0.99 or density ≥ 80, Background fills
  the frame with air colour and skips sky/mountains/clouds/sun.


### Grok: atmosphere toned down
- Air is mostly theme fog + 14% horizon sky (was sky-heavy). Uniform fog
  blend again — per-channel Rayleigh skew had washed far objects to flat blue.


### Grok: pea-soup FOGGY
- FOGGY was only a mild haze (density ~22). Now density ≥ 100 and full
  mountain haze so fog closes in within ~10–15% of draw distance.


### Grok: atmospheric distance (blue air)
- Distance fog uses `atmosphere_air` (horizon sky mixed with theme fog) and
  `fogged_color` with slightly stronger red extinction so mid-distance
  scenery shifts blue before washing out. Road, cliffs, sprites, backdrop.


### Grok: render architecture notes + heavy fog
- `docs/render-architecture.md`: overdraw, y-buffer, screen-split MT, scanline
  assembly — what fits this engine and what does not.
- Weather option FOGGY: dense distance fog without a full storm
  (`with_heavy_fog`). Storms thicken fog more (`1.8×`). England base fog 12.


### Grok: tunnel columns a bit wider, softer bands
- Column width 1.05 → 1.2 segment lengths.
- Wall panel: closer tile colours, ~12 px courses, no dark joint lines —
  high-frequency tile/joint contrast was shimmering under scale.


### Grok: cliff sprite subsample (fps)
- Cliffs were one large billboard per segment (~1.55 seg wide) → hundreds of
  overlapping blits on a long run (~30 fps). Now drawn every 2nd segment near
  the camera, every 3rd far (ppu ≤ 0.12); always at run ends so the silhouette
  does not gap. Sprite width spans stride+0.25 segments; skip if &lt; 2 px.


### Grok: cliff slope toward the road; tunnel columns seamless
- Cliff plateaus now sit on the road side (+x); the long flat outer slope
  falls away on the left (was inverted: high ground on the outer flank).
  Outer ease is t³ for an even flatter fall-off.
- Tunnel wall columns: no outline, no side joint/highlight, so neighbours
  blend without edge flicker.


### Grok: tunnel columns ×3, portal matches ceiling
- Continuous full-width tunnel walls dropped (did not work visually). Side
  walls are column sprites again at ~3× the previous width (1.05 segment
  lengths) so neighbours overlap. Column height uses y_scale so the top
  meets the ceiling.
- TunnelPortal sprite height is set so the arch opening top lands on the
  tunnel ceiling (plain aspect × x_scale made the doorway taller and showed
  sky through the top of the entrance).

### Grok: wider mountain slopes
- Cliff billboards ~1.55 segment lengths; broader plateau crest/base in the
  silhouettes.


### Grok: cliff slope variants
- Five cliff_face silhouettes (steep, talus, overhang, stepped, recessed)
  with lit inner / shaded outer edges. Picked per segment/side so runs of
  cliffs are not one flat billboard. Still cheap (one blit each).
- HD overdraw / GLES road path still open if SD is not enough.

### Grok: cliffs as sprites
- Edge::Cliff no longer fills the face pixel-by-pixel (noise/strata). One
  scaled cliff_face bitmap per segment side via blit_scaled. Rails unchanged.
  Collision / edge_height / rock ground beyond the cliff are the same.

### Grok: software renderer speedups
- fill_trapezoid writes rows directly (no hline call per row).
- blit_scaled opaque path skips Color/blend; fog path blends in-place.
- apply_daylight: binary-search emissive table, fixed-point channel scale.
- Sky fill writes rows without put_pixel; skips sun wash when not needed.
- Tiled renderer: not a good fit — classic maxy scanline already occludes
  by hill; road overdraw is layered trapezoids per segment (grass→road).

### Grok: dual present backends (SDL + GL/GLES2)
- Display can present the software FB via SDL_Renderer (streaming texture)
  or a GL/GLES2 textured quad. VIDEO → PRESENT cycles AUTO / SDL / GL;
  saved in choices. Road rendering stays on the CPU either way.
- Overlay on the GL path re-uploads each item every frame (fine for touch
  chrome); cache if it becomes hot.

### Grok: persist Video / Audio / Game Options
- Choices now stores hd, fullscreen, muted. Restored on startup (CLI
  --fullscreen still forces FS). Game Options / Video / mute / F11 save
  through save_choices().

### Grok: Debug CAR / DRIVER / PASSENGER; menu higher
- Debug menu cycles car model, driver and passenger (all indexes). Changing
  the car calls apply_car(). Panel sits near the top (tighter row spacing)
  so the longer list fits on 240-tall frames.

### Grok: sprite viewer pitch in wide/fullscreen
- Session viewer used a fixed 320x240 buffer while Display::present expected
  the game texture width (wide/HD). Wrong pitch → skewed picture. Viewer now
  matches `display.fb_width/height()`.

### Grok: sun and moon arc across the sky
- `sun_position` / `moon_position` (hour → elevation + azimuth). Sun rises
  left, zenith at noon, sets right; moon opposite. Backdrop draws them on
  that arc, warms the sky near a low sun, larger disc near the horizon.
  Moon is emissive at night. Mirror still has no celestial bodies.

### Grok: sprite viewer exits with Start / B
- Besides Esc, gamepad Start (`pause`) and B (`menu.back`) leave the sprite
  browser. Help line notes ESC/START.

### Grok: Golden Gate Bridge in San Francisco
- `Scenery::GoldenGate`: orange Art Deco suspension towers, main cables and
  suspenders (centred span). `TrackBuilder::golden_gate()` lays a medium bay
  crossing with water rails and three towers. Both SMALL WORLD and GRAND
  TOUR open the SF zone on the bridge; bay water colours on the rails.

### Grok: menu — Debug hour, Video weather/FPS
- DEBUG: HOUR (left/right steps the clock; switches Game Options time to
  Cycle so a fixed Day/Dusk/Night does not snap it back). WEATHER FX and
  FPS moved off Debug.
- VIDEO: SCREEN, RESOLUTION, FULLSCREEN, WEATHER FX, FPS, BACK.

### Grok: horn wakes city windows at night
- In a town/city (`night_glow >= 0.35`) after dark, holding the horn lights
  every window on nearby buildings for a couple of seconds.
- Lit copies of windowed scenery are built at startup (`scenery_lit_`);
  the road renderer swaps them in within `window_wake` world units.

### Grok: Professor driver (Einstein / Doc Brown hair)
- New `HeadStyle::Wild`: fluffy white hair out in every direction (rear
  view cloud + side tufts; front view wide crown and side flares).
- New driver **PROFESSOR** (white/silver hair, light skin). Drivers
  count 6; hospital cycle and sprite sheet pick him up automatically.

### Grok: wasmtime / standalone WASM runtimes
- The Emscripten `kurvenrausch.wasm` is not WASI: it depends on the
  generated JS glue (`a::a` and other minified imports). `wasmtime`,
  Wasmer, WasmEdge and similar cannot instantiate it.
- No practical lightweight WASM runtime supports Emscripten+SDL3 with a
  real window outside the browser. `wasi-gfx` is experimental and not an
  SDL3 ABI; adopting it would mean a separate graphics path, not a flake
  app over the existing module.
- Run path remains `nix run .#kurvenrausch-wasm` (local HTTP + browser).
  README Web section documents the limitation. No `kurvenrausch-wasmtime`
  app was added (it would only fail at instantiate time).

### Grok: Audio menu engine and music volume
- ENGINE and MUSIC levels 0..10; synth splits SFX vs radio. Saved in choices.

### Grok: menu layout — Start In / Track / Screen moved
- Pause: Resume, Restart, Game Options, Video, Audio, Debug, Quit.
- GAME OPTIONS holds Start In and Track; VIDEO holds Screen (wide).

### Grok: fix VideoMenu/AudioMenu outside namespace
- `src/options.cpp` had Video/Audio method bodies after `namespace racer`
  closed; moved inside. Renamed `AudioMenu::Music` to `Radio` so it does
  not hide `class Music`.

### Grok: optional HD (2× internal resolution)
- VIDEO menu RESOLUTION: SD / HD. HD is 640×480 design (wide up to 1280),
  pixel_scale_ 2; projection, mirror, cockpit scaled. Sprites stay pixel art
  (nearest-scaled by the road renderer).

### Grok: menus — Game Options, Video, Audio, FPS, Attract
- Pause: GAME OPTIONS, VIDEO, AUDIO, DEBUG. Debug: FPS toggle, ATTRACT MODE.
- Video: wide / fullscreen. Audio: mute / music track. FPS counter when enabled.

### Grok: Scanner looks more like the KITT reference
- `Body::Scanner` redrawn: rounded coupe silhouette (ellipses + taper),
  continuous red light bar with bright centre, dark glass and seat hints,
  dual tips, blank plate. No show lettering.

### Grok: debug menu + sprite viewer
- Pause menu DEBUG page: toggle HUD, mirror, map, weather FX, headlights;
  SPRITES… launches the sprite browser. CLI `--sprites` for the same without
  the game. Files: `debug.hpp`/`debug.cpp`, `sprite_viewer.hpp`/`cpp`.

### Grok: develop shell (biltoo/Pingus pattern)
- `kurvenrausch-configure` / `-build` / `-run` / `-run-gdb` as PATH scripts;
  `KURVENRAUSCH_SOURCE` + out-of-tree `$KURVENRAUSCH_BUILD_DIR`; reconfigure
  when CMAKE_HOME_DIRECTORY drifts; ccacheStdenv + Debug; package is
  RelWithDebInfo; configure symlinks `build/` for clangd.

### Grok: LSP / clangd
- `CMAKE_EXPORT_COMPILE_COMMANDS ON` in CMakeLists.txt; `.clangd` uses
  `CompilationDatabase: build`; `.gitignore` for root `compile_commands.json`
  and `.cache/`; `nix develop` shellHook hints if the database is missing;
  AGENTS.md + README note. Open the repo root in the editor after `cmake -B build`.

### Grok: Time Car sprite from reference images
- `Body::TimeCar` follows the pixel rear reference (angled body, not a slab):
  tapered stainless, **flux capacitor** visible in the rear window, tall
  vent boxes high on the deck, top mast (first film, no Mr. Fusion), amber/red
  lamp strips, thick bumper, twin dual exhausts. Draw order fixed.
- Base: `22f0782`. Bundle in artifacts.

Tip is Round 18 (headlights, options, tracks, oncoming traffic, more
cars), after Round 17 (touch at screen resolution, wide screen, escapable
police). None of it tested on real hardware or played by hand yet.
Work is committed directly to `master`; Grok still delivers cumulative git
bundles (see AGENTS.md).

Earlier history: the round numbers below
(003.1 ... 008.1) are those of the bundles that carried the earlier rounds,
cumulative from `fc65858 Fix rendering: correct projection, pixel format,
colors & sprites`; the last one, `kurvenrausch-008.1-san-francisco-fc65858`,
ended at the "Document San Francisco and the jumps" commit. 004.1 added the
rear-view mirror on top of 003.1 (`fe8e0df`); 005.1 horn, close-pass wave and
boost, and nitro; 006.1 brake lights, the crash animation, the mini map, fuel
and gas stations; 007.1 the VERSION file, new vehicles, the engine sound,
weather vection and wet spots; 008.1 San Francisco and jumps.

History: 001.1 was built on `d66c91a`; upstream then added a rename and its own
rendering fix, so the work was rebased onto `fc65858` (002.1). 003.1 adds the
licence change, gamepad, zones/biomes, weather, cliffs, audio and screenshots.
Upstream master has since been fast-forwarded to `64fda32`, the tip of 002.1, so
003.1 applied on top of it as a plain fast-forward.
The rebase notes: upstream's rename is kept, its rendering fix is superseded by
the road/framebuffer rewrite, `Color::to_u32()` became `Color::argb()`.

## Round 18: the owner's list

- More variety in the traffic and the cars to drive; oncoming traffic where
  the road allows it, on the country's side of the road; tracks to choose
  in the pause menu ("Small World", the current one, and a longer one with
  cities in each country); a better headlight beam; a menu to switch
  gameplay features (day/night, fuel, nitros, ...)
- Headlights: `headlight_beam()` works in the world now. The road renderer
  records each screen row's ground distance (`RoadRenderer::row_depth()`);
  the beam starts at the car's front (`Beam::start`), widens by
  `beam_spread`, fades over `beam_reach`, turns a little with the
  steering, and lights whatever stands on the ground it reaches (not the
  sky). The car's own pixels are put back after it (`car_night_`).
- Options (`options.hpp`): `Options` (time of day, fuel, nitros, police,
  weather, traffic) in the pause menu's OPTIONS page (`OptionsMenu`,
  `draw_options_menu`, `options_tap`), saved with the choices.
  `Game::apply_options()` puts a change into effect at once: nitro
  capacity (`Nitro::set_capacity`), the front held (`weather_force`), the
  clock held (`advance_clock`), a full tank, the chase ended, the traffic
  respawned (`traffic_factor`)
- Tracks: `build_track(index)`, `track_name()`, `track_count` (2). 0 is the
  old demo track ("SMALL WORLD"), 1 "GRAND TOUR" (`build_track` in
  track.cpp): cities (`city()`: `Decor::Town`, sidewalk verges, a
  `TownStyle` of buildings, the country's `town_tree`) around each
  country's countryside. New scenery: Townhouse(B), Shop, Apartment, Tower,
  FlatHouse (lit windows are `WindowLit`, emissive at night). Both tracks
  pass `check_track()` in the tests. `Game::load_track()`; the pause menu's
  TRACK line (`MenuAction::ChangeTrack`); `Choices::track`; lap records
  carry the track (`LapRecord::track`, a sixth field; older lines are the
  small world) and the record is per track. `--track N` headless
- Oncoming traffic: `Traffic::dir` (-1 oncoming, `oncoming_share` of the
  spawn, never rivals or the police). Every road has one oncoming lane
  (`oncoming_lane()`: leftmost, or rightmost where `RoadTheme::left_hand`,
  set for England, Japan, Australia, India, Kenya and their cities); the
  others go the player's way (`nearest_own_lane()`). Traffic held up below
  its cruising speed (not its current speed, or it gives up once it has
  slowed down behind) passes in a free lane of its own, or else in the
  oncoming one when nothing comes far enough ahead for the whole pass
  (`Traffic::passing`, `overtake_*`); it heads back early with traffic
  coming, and where traffic changes sides. This keeps the long queues
  behind trucks rare (some 10% of the traffic held up, from over 60%).
  Oncoming cars follow each other, swerve
  `oncoming_dodge` out and slow down when the player or an overtaker is in their lane,
  show `vehicle_front` (the mirror their back), and a head-on meeting
  (`check_close_passes`) is a crash. The autopilot keeps to its side
- More vehicles: traffic kinds Hatch, Pickup, Bus (appended after Police
  in `Vehicle`; sprites `make_hatch`, `make_pickup`, `make_bus` and their
  fronts), seven car colours; drivable models 12..16 MINI, PICKUP, COACH,
  ROADSTER, SUPERCAR (new `Body` values use the traffic's sprites)
- Speed: the traffic update compared every car with every other (O(N^2),
  some 500 cars on the Grand Tour); it now sorts the movers along the track
  once a step and looks only at neighbours in range (`nearby`). `World::view`
  looks each component store up once. 3000 headless steps on the Grand
  Tour: 5.2 s before, 0.36 s after
- Emergency vehicles: `body_has_lightbar()` (Patrol, Ambulance); the hazard
  switch toggles `Game::beacon_` instead (lightbar painted over the car with
  `paint_lightbar`, siren, traffic yields as to the horn). Traffic kind and
  model AMBULANCE (`ambulance_model`, `CarRange::Emergency`), handed out at
  the hospital after the drivers (`hospital_ambulance_`)
- Taxi fares: `passenger(nobody)` is the empty seat (the motel cycles
  `motel_passengers`, nobody among them); after them `fares` people who
  hail (`first_fare`). `Game::update_fares()`: driving `taxi_model`, keeps
  `hails_waiting` people at the kerb ahead (`make_pedestrian`); stopped
  beside one with the seat empty, they ride to `fare_zone_` (1..3 zones on)
  and pay there; `fares_paid_` on the HUD. Not tested by playing yet
- Animals (`animals.hpp`): `zone_animal(decor)`; `Game::update_animals()`
  spawns a crossing (`crossings_`, `animal_info().herd` of them)
  `animal_ahead` segments ahead every `animal_wait()`; they walk across
  (sprites flipped with `RoadSprite::flip`), are obstacles to the traffic
  (movers with dir 0), hurry at the horn, and bump or crash the car
- Night lights: `RoadTheme::night_glow` (cities 0.75, San Francisco 0.7,
  the outback 0 ...) lightens the night (`lit_by()`) and turns the sky over
  cities orange (`at_daytime`); street lamps (found while drawing,
  `RoadRenderer::lamps()`) throw warm pools of light (`street_lights()`);
  lit windows and lamp heads are emissive
- Traffic at night: `RoadSprite::lights` (+1 back seen, -1 front seen); the
  road renderer adds a white headlight pool ahead and a red tail glow
  behind (`LampSpot::glow`). Pools light only bare ground: the renderer
  keeps the picture before the sprites (`ground()`), lit only where the
  final picture still shows it
- Resume: `Choices::position/minutes/tank` saved on quitting and every
  `progress_save_seconds` while racing (not in the attract mode, which
  keeps the saved values); the first race after start-up begins there
  (`leave_attract`)
- The attract mode after a while idle keeps the race (`start_attract(true)`,
  `held_race_`: where the car was and the time of day, the progress saved);
  a button goes back to it, the car standing. Only at start-up does the
  attract mode start the race afresh. Not tested by hand yet
- Lots keep to the side traffic keeps to: `Segment::court_side` (-1 where
  the zone is `left_hand`), set by `forecourt_lot()`, which mirrors the
  buildings and signs; `on_forecourt`, the paving, the decor and the
  autopilot follow it
- Chemical plants (`Lot::Chemical`, `chemical_plant()`): standing on the
  forecourt fills a nitro canister every `nitro_fill_seconds`
  (`update_nitro_fill`, `Nitro::add_canister`); `--visit chemical`
- Dealers sell local cars: `CarModel::regions` (bits of `region::`),
  `region_of(country)`, `next_car_offered(..., regions)`: the range's cars
  at home there (all of the range if fewer than two), plus the car the
  player came in
- Las Vegas on the grand tour (between Arizona and Los Angeles):
  `TownStyle::Strip` (Casino, CasinoPyramid, NeonSign pylons), night glow 1;
  neon colours are emissive
- Trains: `Segment::rails`, `TrackBuilder::level_crossing()` (a straight,
  `Scenery::CrossingSign` either side), `Track::crossings()`. `Game::
  update_train()`: decided `train_chance` once per crossing when the car
  is `train_decide_min..max` segments away; out of sight the train re-times
  itself to the car's arrival so its tail clears the road `train_margin`
  seconds before (a near miss when driving on steadily); in sight it runs
  on. Hitting it is a crash; the traffic stops for it (movers). Lamps flash
  (`crossing_sign(lit)` drawn over the sign). No sound for it yet
- Movie cars (`CarRange::Secret`, kept out of the README on purpose), in
  `Game::update_movie_cars()`:
  - SCANNER (talking car): drive slowly and straight into the back of the
    one black truck with its ramp down (`Traffic::ramp`, in the USA); its
    nitro leaps
  - TIME CAR: 139..145 km/h (88 mph) held 4 s; a flash, sparks, the clock
    jumps 6..18 hours, every time
  - SPY CAR: the horn while a sports dealer offers its cars; its horn drops
    oil behind it, and a chasing police car that hits oil gives up
  - INTERCEPTOR: at night, flat out (95% of the car's top speed) through
    the outback for 10 s
  Their looks: `movie_car_extras()` draws the scanner light, the coils, the
  blower over the player's car
- Tunnels: `Segment::tunnel` (`TrackBuilder::tunnel()`); the renderer draws
  walls for the verges and a ceiling `tunnel_height` up, with lamps; nearer
  ceilings clip what is beyond from above (`Slice::top`), and past a mouth
  everything beyond is clipped to the opening (`Slice::left/right`); seen
  from inside, the wall round the way out is filled in. `TunnelPortal` at
  both ends (opening = `tunnel_half_width`, `tunnel_height`). No weather,
  animals or fares inside. Bridges (`bridge()`: rails, water beyond,
  `BridgeTruss` frames) and `overpass()`

## Round 17: touch controls at screen resolution, the wide screen

The touch controls stopped at the 4:3 picture's edge on phones: with
`SDL_RenderSetLogicalSize` SDL maps finger events onto the picture and
clamps the ones on the black bars to its edge. Now:
- `Display` sets no logical size; it scales the framebuffer into
  `picture()` itself, so fingers stay relative to the whole window
  (`touch_to_screen()`, `screen_to_framebuffer()` for the menu taps)
- `Overlay` (`overlay.hpp`): discs, text and rectangles as alpha images,
  made once per look and cached as textures by `Display::present()`, drawn
  over the picture at screen resolution; `Overlay::draw()` paints them into
  the framebuffer for headless screenshots (screen = 320x240 there)
- `TouchControls::set_layout(TouchLayout)`: the pedals keep to the screen's
  right edge, the steering pad to its left, sizes scale with the screen's
  height (`unit()`); the pause button stays on the picture
- The wide screen: SCREEN in the pause menu (`PauseMenu::Screen`,
  `MenuAction::ToggleWide`, saved as `wide` in the choices). `Game::width_`
  follows the screen's shape each frame (`screen_width()`, 240 high, 320 ..
  `max_width` 640, even) via `set_width()`, which resizes the framebuffer,
  the display's texture and the weather. The horizontal scale stays
  `x_unit` (160 pixels per world unit, `RoadView::x_scale`), so a wider
  picture shows more to the sides; the HUD keeps to the edges, the mirror
  centres, the cockpit's dashboard is centred with its edges carried on.
  `--width W` for headless screenshots
- Not tested on a real phone yet; the live switch only on a 4:3 dummy
  window (the headless runs cover the wide rendering)
- Police: escapable by driving well. Closing in near, the police car runs
  at `chase_pace` (0.97) of the standard car's top speed, up to
  `chase_catch_up` more when far behind, so a car kept flat out holds it
  off until it gives up (`chase_give_up`); falling below that pace lets it
  catch up. Escape (lead or time) is reported once, the police car then
  drops back (`Leaving`, `giving_up`). HUD: POLICE and an escape meter
  under the mirror (`escape_progress()`). Pulled over, the forced brake no
  longer engages reverse (`reverse_armed_` held off)

## Round 16: day and night, drivable cars, attract mode

The owner's list: day/night cycle (`4e64766`), every car drivable with
sports and everyday dealers (`693e2bc`), touch fix (`5d9543f`), controller
remap without chords (`79c5e8f`), and the attract mode:
- `Game::start_attract()` at start-up and after `attract_idle_seconds` (120)
  without `InputState::any_input` (a key, button, tap, a held finger, a
  stick or trigger pushed well over); any input leaves it with `reset()`
- `update_attract()`: only the traffic, background, weather, clock and
  audio run; the hidden player car sits `player_z` behind the followed car
  (`attract_car_`, a Car/Van/Truck, a new one every 20 s, alternating the
  Chase and Far views; the player's view comes back afterwards). No laps,
  police or collisions; `update_traffic` leaves the player out of the movers
- HUD: zone banner, title, blinking prompt (`HudState::attract`)
- `--attract` for headless screenshots

## Round 15: Android min SDK 22 (Android 5.1)

Lowered the Android package / min SDK from API 24 (Android 7) to API 22
(Android 5.1), matching Pingus. Changes:
- `flake.nix`: `packagePlatform = "22"`, `platformVersions = [ "22" "33" ]`
- `mk/android/app/AndroidManifest.xml`: `minSdkVersion="22"` (target stays 33)
- README Android section updated

No code changes; the build pipeline already took `PACKAGE_PLATFORM` from
the flake. Not re-tested in an API 22 emulator here (no display / long
build); the same NDK 29 path works for Pingus on API 22.

Rebased onto master after upstream added: mini-map zoom (`720c2cf`), police
stop from in front (`2b74d7d`), and light switches / headlights / indicators /
hazards (`4cab353`).

## Round 14: ports (touch, Windows, Android, R36S), done

All built on Linux from the flake; `nix flake show` lists them.
- Touch controls (`touch.hpp`): drag-steering pad, GAS/BRK/NOS/HB/H, pause
  button right of the mirror, taps on the pause menu (`menu_tap`,
  `PauseMenu::choose`). Shown once the screen is touched; `--touch X,Y`
  holds fingers headless. Tested in Chromium (touch events) and Android.
- Windows (`nix/windows.nix`): MinGW cross build with the nixpkgs'
  MinGW SDL3, GUI subsystem, icon resource (`data/kurvenrausch.rc.in`,
  `data/icons/kurvenrausch.ico` from `tools/make_icons.py`), zips for win64
  and win32. Tested under Wine (headless and live with Xvfb + xdotool).
  State in `%APPDATA%\grumbel\kurvenrausch` (SDL_GetPrefPath).
- Android (`nix/android.nix`, `mk/android/`): ndk-build after Pingus, SDL3
  from nixpkgs, NDK 29, API 22+ (Android 5.1; was 24), three ABIs, landscape via
  SDL_HINT_ORIENTATIONS, back button pauses. Tested in an API 24 x86_64
  emulator without KVM (slow but works). Note: on the rotated emulator
  `adb input` x coordinates are rescaled; SDL's normalised coordinates were
  right. Min SDK lowered to 22 to match Pingus.
- R36S / ArkOS (`nix/r36s.nix`, `mk/r36s/`): sysroot from Ubuntu eoan
  arm64 .debs (hashes from the archive's Packages index), libstdc++ 9
  headers + nixpkgs GCC 16, SDL3 built against the sysroot, `-mno-outline-atomics`,
  `libgcc_s_asneeded` script. PortMaster zip. Tested under qemu-aarch64 on
  an eoan userland. Not tested
  on real hardware: the pad mapping comes from PortMaster's control.txt.
- Fixed on the way: `Store::make_dir()` on Windows (bare drive `C:`).

Open: real-device tests (R36S, a phone, Windows); the libc++_shared.so in
the APK is large (unstripped by the NDK?); an Android release key.

## Round 13: cliff relief, WebAssembly build, done

- Cliffs: ridges and gullies with lit and shaded flanks, ledges, a ragged
  top (`cliff_relief` in `road.cpp`).
- WebAssembly, after Pingus and SuperTux Origins: `nix build
  .#kurvenrausch-wasm` makes the site, `nix run .#kurvenrausch-wasm` serves
  it. SDL3 is built offline from nixpkgs' source (`sdl3-wasm`); the game
  builds with `emcmake`, the CMake `EMSCRIPTEN` branch adds the link flags
  and the shell and installs the site. `Game::frame()` is one frame, driven
  by `emscripten_set_main_loop` in the browser; the `Game` lives on the heap.
  The state directory (`/home/web_user/.local/state`) is an IDBFS mount,
  synced after every write. Verified in headless Chromium over the DevTools
  protocol: driving, pause from the page, Esc, records surviving a reload.
- Open: touch controls for phones; the gamepad in the browser is untested;
  `ScriptProcessorNode` audio (SDL's Emscripten backend) is deprecated in browsers.

## Round 12: the owner's list, done

Requested (the owner's untracked `TODO` file in the repo root, which stays
untracked and uncommitted, plus requests made along the way), each its own
commit:
- Handbrake (Ctrl, left shoulder): the rear slides, sharper turns, smoke.
- Reverse: brake to a stop, let go, press again (`reverse_armed`).
- Faster steering at low speed (`steer_rate`); smoother fork entry
  (`fork_bend_push`, fixed draw order of the two roads).
- Driver and passenger as a layer (`make_occupants`), seen through the rear
  window of closed cars, the player's and the traffic's.
- Pause menu on Start / P: resume, restart, start in a chosen country, quit.
- Dirt (puddles, crashes, oil; rain rinses it slowly) and car washes.
- Lots generalised (`Lot`, `Track::lots`, one offer panel, `--visit KIND`):
  car washes, motels (passenger), hospitals (driver; a crash leaves a
  bandage until a hospital), truck stops (the Big Rig, `truck_model`).
  Changing car gives a clean car (fuel unchanged; gas stations refill).
- State in `$XDG_STATE_HOME/kurvenrausch/` (`state.hpp`): `choices` (car,
  driver, passenger, view, radio) written atomically, `laps.tsv` appended;
  the fastest lap there is BEST. Headless runs never touch it.
- Camera views (C / Back): chase, far, bumper, cockpit (`views.hpp`; only
  the picture changes, the physics keep the chase camera as reference).
- Dynamic weather (`climate.hpp`): a drifting front, per-zone `showers`,
  storms darken and thicken the fog and cut grip, lightning and thunder.
- Radio (`music.hpp`): three sequenced songs, N / right stick flick.
- Police chases (`police.hpp`): the police car is a `Traffic` entity of
  kind `Police` moved by `Game::update_police`, never closer than
  `police_min_gap` (7 segments: further would hide it below the mirror's
  edge, closer it would be drawn over the car).

Handoff notes:
- Headless options added: `--handbrake`, `--brake`, `--pause`, `--dirt`,
  `--wash`, `--visit`, `--view`, `--storm`, `--music`, `--police`, `--car 4`
  (the truck). The autopilot visits lots slowly; start it well before one
  (`--zone 5 --frames 1600 --dealer` stands at the Italian dealer).
- `RoadTheme` has a size tripwire in `mix_themes()`; new fields need blending.
- Not verified by ear: the thunder, siren and music levels were checked by
  measurement only (RMS, peaks, band power).

## Round 11: smooth forks, six more countries, done

Requested: the transitions where the road splits feel rough; even more
countries (Korea, India, Africa and so on).

Forks, what was rough and what changed:
- The S-bends switched a constant curvature on, flipped it halfway and
  switched it off: now a full sine over 70 segments (`TrackBuilder::fork`),
  same 3.75 half-widths apart.
- The other road was cut off where the routes had parted and popped up where
  they meet: now it stays alongside the whole way at that distance
  (`update_branch_offsets`), with its own scenery (`other_route_segment()`,
  drawn shifted by the offset); scenery facing it stays between the roads
  (offset plus width at most 2.6, `facing_branch`); none at all in the bends
  (`branch_bend`).
- Changing road snapped the view to the new road's heading and position:
  now only while the roads overlap (centres under 1.5 apart), with a margin
  (`nearer_other_road`, no flipping while they coincide), and the camera keeps
  where it stood and looked (`RoadView::yaw` and `shift`, measured at the
  camera, which is a few segments behind the car) and moves over in 0.35 s.
- Measured on renders of every step through both forks: the biggest jump
  between frames fell from 1.8 to 1.2 times the usual going straight through,
  from 2.3 to 1.4 when changing road late. Traffic on a fork still drives on
  whichever route is active.

Countries (16 zones now): Egypt (Nile), Kenya (Masai Mara), India
(Rajasthan), Korea (Seoraksan), Australia (Outback) and Brazil (Amazonas),
with `make_theme()` for the common part of a theme, a decor rule each and
fifteen sprites. Order: Europe, Egypt, Kenya, India, Korea, Japan,
Australia, the USA, Brazil (ends the lap). Each has a gas station.

Verified: builds warning-free; tests (branches: smooth curvature, offsets and
headings, scenery between the roads; 16 zones; the rest as before);
ASan+UBSan through both forks changing road, crashes in each new zone, a
12000-step lap; screenshots of every new zone and sprite.

## Round 10: more countries, narrow roads, oil, car dealers, done

Requested: more countries, some with different streets (England with narrow
roads); rare oil slicks; puddles mostly in the rain regions; a car
dealership to change cars.

Design decisions:

- Puddles: the fair-weather chance dropped from 0.3% to 0.03% per segment;
  the rest follows rain and snow. Tested per zone (dry zones at most 3,
  properly wet ones at least 3, over ten times the density).
- Road width (`RoadTheme::road_scale`, blended like the rest of a look):
  `Track::half_width()` per boundary and `half_width_at()` along the track
  replace the constant wherever half-widths meet world units (projection,
  camera, scenery and traffic placement, fork offsets, the car against the
  road). At the standard width renders are pixel-identical to before.
- Zones (10 now): England (Cotswolds, road 0.62 wide, white edge lines, hedges
  and dry-stone walls at 1.12, oaks, phone boxes, drizzle) and the Netherlands
  (Holland: flat, tulips, windmills, a canal behind a rail) between France
  and Germany; Japan (Fuji: cherry trees, torii, stone lanterns, a big
  snow-capped mountain, road 0.75 wide) after San Francisco, ending the lap.
  Each has a gas station. Traffic still all drives one way (no left-hand
  traffic shown in England or Japan).
- Patches: wet spots became `Segment::patch` (Water, Oil) with
  `patch_under()`; rounder (root of a sine). Oil: about four a lap, any zone;
  above 15% of top speed 8% grip, a twitch, the sprite flicking, squeal.
- Cars: `CarModel` (Spider, GT Coupe, Hot Hatch, Muscle; top speed,
  acceleration, grip factors; none dominates). `apply_car()` sets the Player;
  grip multiplies the road's. Traffic and the speedometer use the standard top
  speed (`base_max_speed_`), so km/h differ by car; the revs are the car's own.
- Dealers: `TrackBuilder::car_dealer()` (a forecourt lot like a gas station's,
  `Segment::dealer`, showroom and sign; refuelling ignores them), in Tuscany
  and California. Stopped on the forecourt the HUD shows the offer; each push
  of the steering changes car (with a chime); you leave in the one showing.
  Headless `--car N` and `--dealer` (the autopilot pulls in and stays).

Verified: builds warning-free; tests (puddles per zone, oil, road width
blending and drawing, car models, sprites per model, zones by name);
ASan+UBSan (a full lap in the Muscle car with sound, a dealer visit with a
switch, an oil slick, steering crashes in England, Holland and Japan, the
live loop); `reuse lint`; screenshots of the three countries, oil, puddles,
the dealer and three other cars.
Not verified: how the cars and the narrow lanes feel in play.

## Round 9: Linux desktop integration, done

Requested: a man page, a .desktop file, an icon and the rest of the Linux
desktop integration. (Also: links in the README credits.)

- App ID `io.github.grumbel.kurvenrausch` (the GitHub home, reverse DNS):
  `data/<id>.desktop` (Game;ArcadeGame;, StartupWMClass = the ID),
  `data/<id>.metainfo.xml` (AppStream: description, URLs, screenshot from the
  README image on GitHub, controls, OARS, provides the binary; CC0-1.0 as
  AppStream demands; no <releases> yet, add one per release),
  `data/kurvenrausch.6.in` (man page, section 6, version and the last commit's
  date filled in by CMake; Nix passes the date from `self.lastModifiedDate`).
- Icon: `make_app_icon()`, 32x32 pixel art drawn by the game (a road into a
  sunset with the red car); the window icon (`Display::set_icon`) and
  `--icon FILE`; `tools/make_icons.py` writes hicolor PNGs (16 averaged; 32,
  64, 128, 256 whole multiples) and a scalable SVG of pixel rectangles. The
  window's X11 class / Wayland app ID is the app ID so desktops match it.
- CMake install rules (GNUInstallDirs) for all of it; the flake's package now
  uses them. Tests: the man page documents every `--help` option; the
  validators (`desktop-file-validate`, `appstreamcli validate`, `mandoc -T
  lint`) run when found, the dev shell has them.

Verified: all five tests pass with the validators; `cmake --install` and
`nix build` produce bin/, applications/, metainfo/, icons/hicolor/ (5 sizes
and scalable) and man6/; `reuse lint`; ASan on the live loop and `--icon`.
Not verified: how a real desktop shows it (the icon in a launcher, the window
matched to the entry under X11 and Wayland).

## Round 8: rolling tyres, forks, done

Requested: a spinning effect on the tyres (flicker, fitting the style);
branches in the road to different subsections of the track.

Design decisions:

- Tyres: every vehicle sprite (rear, front, the player's car) in three tread
  frames, the tread rows shifted a pixel each; `SpriteSheet::tyre_frame()`
  picks one per 25 units driven, so slow they roll, fast they flicker. Traffic
  uses its position, the player the distance its wheels rolled.
- Forks (`Branch`, `TrackBuilder::fork()`): two routes of exactly the same
  length that join again, so every position after the join is the same either
  way (lap length, zones, start line, traffic need no special handling). Only
  the active route's segments are in `Track::segments`; `choose_branch()`
  swaps them. Each route starts with a flat S-bend away from the other (50
  segments, ending 3.75 half-widths apart either side) and ends with one
  back; the shorter middle is padded back to the starting height. The other
  route's road is drawn beside ours (road, rumble strips, lane dashes) from
  per-boundary offsets (`branch_offset()`, the renderer's curve recurrence on
  the difference of the routes' curves), only where they part and meet; in
  between it is out of sight. Scenery keeps off the side facing the other
  route there (`Segment::facing_branch`). Both routes are decorated and get
  wet spots. Signs with arrows stand 10 segments before the fork; the HUD
  names both routes for 200 segments before it.
- Choosing: while the routes part, the car is on whichever road it is
  nearer to (`nearer_other_road()`); crossing over switches the active route
  and re-measures the car's lateral position from it. The choice is announced
  as the roads separate; the mini map is recomputed for the chosen route.
  Traffic keeps its positions and so is on whichever route is active.
- Forks: Germany AUTOBAHN (fast, gentle) / LANDSTRASSE (twisty, hilly), after
  the gas station; Arizona ROUTE 66 (open desert) / CANYON ROAD (between rock
  walls). The default (and the autopilot's) is the right route.

Verified: builds warning-free; tests (tread frames, both forks: equal
length, heights, decor, the offsets at fork/apart/join, swapping, the choice
rule); ASan+UBSan through both forks taking the left route, a full lap and
the live loop; screenshots of the approach, both routes parting, both forks.
Not verified: how choosing feels in play. Known simplification: traffic on
a fork drives on whichever route is active, so cars near the fork can jump
across when the player switches while the roads still overlap.

## Round 7 (008.1): San Francisco, hills, valleys and jumps, done

Requested: a San Francisco biome with huge hills and valleys and jumps.

Design decisions:

- Zone 7, "USA / SAN FRANCISCO", after the California coast; the lap's final
  descent (`downhill_to_end`) now ends it. City look: concrete sidewalks for
  grass, grey kerbs, pale sky with haze, two lanes with US markings.
  `Decor::City`: Victorian row houses (three colours) every 4 segments on
  both sides at 1.35, the odd tree, street lamps at the kerb.
- Streets: `TrackBuilder::slope(len, grade, curve)` adds straight constant
  grades, so the grade changes abruptly at each crossing (6 flat segments),
  as on the real hills. Grades 35-55%, a valley floor in the middle, a gas
  station (every zone has one). The existing hills are eased and never jump.
- Jumps (`step_vertical`, tested): on the road the car keeps the rate it
  actually rose at over the last step; if carrying on with that under gravity
  (40000 units/s^2, arcade-strong so flights last ~0.5 s) would clear the road
  by more than 15 units, it takes off. A 50% crest launches it above about a
  third of top speed. In the air: no steering, traction or brakes (nitro
  still pushes), no collisions with scenery or traffic (you can fly over
  cars); the camera follows 70% of the height and the car sprite lifts by the
  rest (capped at 40 px); the revs flare. Landing: thump, dust, a rumble and a
  short squash, a little speed lost, by impact. Any teleport of the car
  (restart, crash recovery, knock-backs) calls `place_on_road()` first.
- The zone sheet in the README is now 4 columns wide for 7 zones.

Verified: builds warning-free, tests (jump physics, the zone's grades,
heights, jumps at top speed and none in the Black Forest, decor; 7 zones);
ASan+UBSan through San Francisco (with nitro and a crash), a full lap and the
live loop; `reuse lint`; screenshots of the streets and a jump from take-off
to landing. Not verified: how the jumps feel to play; the car's own shadow
lifts with it in the air (no separate ground shadow, the road under the car
is below the bottom of the screen).

## Round 6 (007.1): version, vehicles, engine, vection, wet spots, done

Requested: a VERSION file (owner's rules: single source of truth, `-dev` in
git, Nix dev builds append `.revCount+g<rev>`, `--version`); vans, trucks
and rare rival sports cars; a more dynamic engine with more bass; rain and
snow with vection according to the speed; wet spots on the road.

Design decisions:

- VERSION: `0.1.0-dev`; CMake reads it into `PROJECT_VERSION_FULL` (or takes
  `-DPROJECT_VERSION_FULL`), gives `project()` the numeric part and the game
  `KURVENRAUSCH_VERSION`; the flake builds the dev string with
  `self.revCount or 0`. No other docs for it, as asked. Release: set VERSION
  without `-dev`, commit, tag `v` + version, bump to the next `-dev`.
- Vehicles (`vehicles.hpp`, tested): kind, width, speed range, colour count
  and share (cars 55%, vans 22%, trucks 17%, rivals 6%). Pixel art at the
  cars' 6.25 units per pixel, rear views with indicator and brake variants,
  front views for the mirror. Trucks are slow, so traffic queues behind them.
  A rival cruises at 78-90% and races at 97% of the player's top speed while
  the player is within 30 segments ahead of it or 7.5 behind.
- Engine: measured before changing (the level only followed the throttle,
  bass under 200 Hz fell from ~90% to ~8% of the energy above mid revs, no
  transients). Now every firing kicks a pipe resonance at twice the firing
  frequency and a 68 Hz body resonance; the three firings of a revolution
  differ, keeping bass at the revolution rate; level builds with the revs;
  a surge on opening (slow throttle follower), exhaust pops on the overrun
  (also on upshifts). Four tests pin this and fail on the old engine. Not
  heard on real speakers.
- Vection: particles also flow out from the vanishing point at
  `outflow_rate * speed * distance` (more for near ones); streaks follow the
  motion and grow with the outflow only, so standing looks as before; at
  speed they are fed back in around the middle. Tested.
- Wet spots: `Segment::wet_x/wet_w`, tapering like forecourts; chance per
  segment 0.003 + 0.03 * max(rain, snowfall), never in the desert, clear of
  the start and forecourts. Above 35% of top speed the car aquaplanes (grip
  x0.35, twitch, drag, pad buzz); spray and mist particles, splash sound.

Verified: every commit builds warning-free and passes the tests; ASan+UBSan
(full lap with horn and nitro, refuelling, crashes in three zones, live
loop); TSan (live loop, harness incl. splash); `reuse lint`; screenshots of
rain and snow standing and at speed, wet spots and aquaplaning spray, the new
sprites, a truck and a van in traffic and a truck's cab in the mirror.
Not verified: the sound on speakers; a rival up close in a run (its sprites
were checked); how aquaplaning feels.

## Round 5 (006.1): brake lights, crash animation, mini map, gas stations, done

Requested: working brake lights; a crash animation when going off course at
high speed; a mini map; a gas station.

Design decisions:

- Brake lights: lit variants of every rear car sprite (white-hot lamps, light
  spilling onto the bodywork, a third brake light; unlit lamps darker so the
  difference shows even on the red car). The player's light up with the brake
  pedal. Traffic now really brakes: behind something slower in its lane that
  it can't pass (another car, or the player) it follows (`follow_speed`,
  tested) instead of driving through it, and its brake lights show when it
  slows by more than 2% of top speed (no flicker while following steadily).
- Crash: hitting solid scenery off the road at 40% of top speed or more
  starts it (slower is the old knock). `crash_pose(t, side)` (pure, tested)
  drives it: two rolls through three decaying hops with a slide outwards
  (1.5 s), at rest (0.5 s), then put back in the outermost lane on that side
  while blinking (0.8 s). Dust puffs and debris are screen-space particles; a
  thump on each touchdown. Input is ignored meanwhile, nitro is cut. The car
  sprite is rotated with the new `Framebuffer::blit_rotated` via
  `RoadSprite::angle`. The trigger is the collision, as in OutRun: running
  onto open ground still just slows the car. Ask if leaving the road at speed
  should crash on its own too.
- Mini map: `track_map()` (tested). A pseudo-3D track isn't a geometric loop
  (the bends add up to 0.58 turns here) and taken literally its hard bends
  turn 170 degrees and cross over. So bends are damped (x0.6), the missing
  turning is spread evenly so the lap makes one full turn, and the remaining
  gap is spread along the path. Top right, under the lap times.
- Fuel: `Fuel` (tested) burns with the engine load, a tank lasts 100 s at
  full load (about 1.25 laps in practice). Below 3% the engine sputters, empty
  it dies (no drive, engine sound off, no nitro); standing empty for 3 s the
  driver pours in a 15% spare can. HUD gauge bottom left, blinking red when
  low. Not refilled on laps.
- Gas stations: `TrackBuilder::gas_station()`: a flat straight with a paved
  forecourt on the right (`Segment::forecourt`, out to 2.3 half-widths,
  tapering in and out), a sign before it, two pumps and the shop. One per zone
  (tested), placed off the cliff/rail runs; decor keeps clear. No off-road
  slowdown or gravel on the forecourt. Below 8% of top speed on the full-width
  forecourt the tank fills in 4 s, with a pump hum and gurgle and a chime when
  full. The route is 336 segments longer for it, so zone positions moved.
- Headless: `--fuel L` starts with L of a tank, `--steer-from N` starts the
  held steering at step N (for crashes). The autopilot pulls in when below
  45% with a station within 120 segments.

Verified: builds warning-free; unit tests (follow speed, fuel, crash pose and
touchdowns, rotated blits, the map's closure and orientation, stations, the
engine-off, pump and chime sounds); ASan+UBSan on full laps (with refuelling,
horn, nitro, running dry, crashes in several zones) and the live loop; TSan on
the live loop and on a harness switching engine/pump and triggering chimes
from another thread; screenshots of brake lights, a full crash sequence, the
map, stations in every climate, refuelling and running dry.
Not verified: interactive feel (crash threshold, fuel range, how easy pulling
in is: steering is speed-scaled, so it is easier to move over before slowing
right down), sounds on real speakers.

## Round 4 (005.1): horn, close-pass wave and boost, nitro, done

Requested: a horn on a button that the other drivers react to; a hand
gesture and a little boost whenever passing near another car; nitro on a
button.

Design decisions:

- Buttons: horn H / pad X or left shoulder (held), nitro Space / pad Y or
  right shoulder (a burn starts on the press). `InputState::horn/nitro`,
  mapped in the pure `merge_pad` (tested).
- Rules live in `driving.hpp` (pure, tested): `Nitro` (3 canisters, refilled
  on every lap, 3 s burns: +150% thrust, top speed x1.3, fading over the last
  0.4 s), `limit_speed` (throttle can't pass the top speed; above it the car
  slows by 15% of top speed per second), `boosted_speed` (+8% of top speed,
  not beyond x1.1), `close_pass` (gap to the car goes from ahead to behind,
  centres within two car widths), `yield_lane`.
- Horn reaction: cars up to 60 segments ahead within 0.45 half-widths of the
  player's line pull over to the nearest free lane out of the line, faster
  than a normal lane change ("startled" for 1.5 s). They never cut across the
  player's line unless dead ahead in it, and then go to the side they lean to.
  The honk is checked every step while held, so cars entering the range react.
- Indicators: every lane change (passing or yielding) blinks the indicator of
  that side; derived from `target_x` vs `x`, no extra state. Rear sprites and
  the mirror's front sprites have signal variants.
- Close pass: per-car `Traffic::gap` remembers the signed distance to the
  player's car; the step it flips from ahead to behind with the cars close
  sideways is a pass: whoosh (`Synth::trigger_whoosh`), boost, a pad pulse and
  a 1.2 s wave. Passed on the left the driver waves out of the left side, on
  the right the passenger out of the right. The player sprites have 12 rows
  of headroom for the arm (`SpriteSheet::player_headroom`).
- Nitro visuals: a white-hot burst with flickering tongues flaring outwards
  and up from each exhaust (the pipes are too close to the bottom of the
  screen for a flame streaming at the camera); HUD canisters bottom right,
  the burning one draining. Sound: a deep roar plus hiss, engine at full load.
- Horn sound: 415 + 523 Hz (a major third), soft-clipped and filtered.
- Headless: `--horn` holds the horn, `--nitro N` presses nitro at step N.

Verified: builds warning-free; unit tests (input mapping, nitro, speed rules,
pass detection, yielding, horn/nitro/whoosh spectra); ASan+UBSan on full laps
with horn and nitro and in several zones, and on the live loop; TSan on the
live loop and on a harness setting horn/nitro and triggering whooshes and
crashes from one thread while another renders; `reuse lint`; screenshots of
the flames, the HUD, the wave on both sides, and a honked car blinking and
pulling over before being passed with a wave.
Not verified: how it plays and sounds interactively (horn and whoosh levels,
whether the boost and nitro feel right); a real pad's button layout.

Ideas: traffic honking back or flashing; a nitro FOV kick or speed lines;
refill nitro by close passes as well; a rude gesture variant for being cut
off.

## Round 3 (004.1): rear-view mirror, done

Requested: a mirror at the top of the screen showing what goes on behind the
car. Delivered as a 112x30 mirror centred at the top, in a housing on a stem.

Design decisions:

- No separate renderer: `RoadView::direction = -1` makes `RoadRenderer` walk
  the segments backwards from the camera (`cam_z = (z - camera) * direction`,
  near/far edges and heights swapped, loop seam handled both ways). Lateral
  positions keep their sign, which is exactly the mirror image (left stays
  left), so nothing is flipped; curves accumulate with the same sign (a
  right-hand bend curves right behind the car as well). Unit-tested in
  `test_road_mirror`.
- `RoadView::horizon` / `y_scale` let a view put eye level anywhere and keep
  the main view's proportions in a framebuffer of another shape; 0 keeps the
  old H/2 behaviour, the main view renders bit-identically to before.
- The mirror camera sits at the car (not the chase camera), 700 units up,
  depth 1.2 (narrower than the main view); constants at the top of game.cpp.
  It renders into its own `Framebuffer` and `RoadRenderer` (the slices are
  per renderer), then `Framebuffer::blit` copies it into the housing.
- Backdrop: `BackdropView {horizon, zoom, mirror}`. Mirrored, the layers show
  the opposite half of their panorama, flipped and scrolling the other way;
  no sun (it is ahead). Cloud positions are now altitudes above the horizon.
- Sprites: traffic shows its front in the mirror (`make_car_front`, driver on
  the left as a mirror shows it), billboards their back
  (`SpriteSheet::scenery_back`); other scenery is the same from both sides.
- HUD: the lap counter moved from the top centre to under the lap time; the
  country banner and the lap messages moved down a little to clear the mirror.

Verified: builds warning-free, unit tests, ASan+UBSan on a full headless lap,
on positions around the track including both sides of the lap seam, and on
the live loop with the dummy drivers; `nix build` (now available, works);
screenshots of every zone, the start gantry and billboard backs behind,
traffic behind, uphill behind, bends.
Not verified: how it looks/feels in interactive play on a real display.

Ideas: a key to toggle the mirror; weather drops on the mirror; headlights of
cars behind in a night stage.

## Round 2 (003.1): done

Requested and delivered: README screenshots; SPDX headers with
`reuse lint` clean (GPL-3.0-or-later, "2026 Ingo Ruhnke <grumbel@gmail.com>");
biomes, weather, countries and a cliff road; synthesised engine and tyre sound;
SDL GameController support.

Design decisions (so work can be continued from here):

- Licence: the README used to say MIT; the owner asked for GPL-3.0-or-later.
  Headers in source files, `REUSE.toml` for docs/other files, text in `LICENSES/`.
- Input: `InputState` is analog (throttle, brake, steer in -1..1); keyboard is
  digital 0/1, pads add analog sticks/triggers, merged by max. The pad mapping
  is a pure function (`merge_pad`) and unit-tested; SDL only feeds it. Hot-plug
  and rumble are handled in `Input`.
- Zones: the track is a list of `Zone`s (country, region, `RoadTheme`, decor
  rule). `RoadTheme` is a blendable look (colours, fog density, rain, snow,
  grip, sun, haze, ...); `Track::finish()` precomputes per-segment looks with
  smooth transitions, also across the lap seam. Discrete fields (lane count,
  markings) come from the nearer zone. `mix_themes()` must list every field;
  a `static_assert` on `sizeof(RoadTheme)` reminds you when you add one.
  Background, fog, weather, handling and sound read the look at the player.
- Roadside edges: per segment `Edge {None, Rail, Cliff}` per side, with a fade
  at the ends of a run (`Track::edge_height`). Drawn as column-filled quads in
  the far->near pass, not as sprites; ground beyond is rock (cliff) or
  sea/valley (rail). Solid via `barrier_limit()`. Decor never goes on an edge
  side (checked by a test).
- Weather: screen-space rain streaks / snowflakes driven by look intensities;
  fog is the look's density; wet/snow reduce grip (steering authority, more
  centrifugal push, earlier skidding).
- Audio: `Synth` is pure DSP (no SDL) so it is rendered offline in the tests and
  analysed by spectrum; `Audio` wraps the SDL device; parameters cross threads
  as atomics. `--wav FILE` dumps the sound of a headless run.
- Lap detection counts only forward crossings of the start line
  (`crossed_line_forward`); the old check counted any backward step as a lap.

Verified: every commit builds warning-free (-Wall -Wextra -Wpedantic, GCC 13)
and passes the unit tests and `reuse lint`; ASan/UBSan clean on full headless
laps (also with `--wav`) and on the live loop with SDL's dummy drivers;
ThreadSanitizer clean on the live loop (audio thread vs game thread); gamepad
path checked with SDL's virtual joystick; screenshots checked for every zone,
the zone transitions and the cliff/rail stretches; sound checked by spectrum
(engine pitch tracks the revs, effect bands, levels, no clipping).

Not verified: how the sound actually sounds to a human or on real audio
hardware; a physical gamepad; the Nix build (no Nix in the sandbox); how the
game feels to drive interactively. The autopilot laps in about 2'12" (traffic
included) against about 1'47" at top speed, because it does not dodge cars.

## Done earlier (002.1)

- AGENTS.md / TODO.md / .gitignore.
- ECS: const access fixed, destroy() removes entities and components.
- SDL presentation split from software drawing (Display / Framebuffer);
  ARGB8888 channel order fixed; software renderer fallback; leaks fixed;
  F11 / Alt+Enter fullscreen; headless `--screenshot/--frames/--position`.
- Road rewritten the classic way: correct projection units, smooth curve
  accumulation, near->far road with occlusion line, far->near sprites with
  per-segment clip, fog, rumble/grass bands, lane dashes, start line.
  Track data (Segment with y1/y2, RoadTheme) and TrackBuilder with eased
  curve/hill sections. 320x240 framebuffer shown at 3x.
- Fixed 60 Hz physics: speed-scaled steering, centrifugal push, off-road
  slowdown, crashes into solid scenery, start-line lap timing.
- Procedural pixel-art sprites (palm, tree, bush, boulder, billboard,
  gantry, player car x3 frames, 4 traffic liveries) with scaled, clipped,
  fogged blitting; 5x7 bitmap font.
- Parallax backdrop: banded sky, clouds, mountains, hills with haze.
- HUD: lap time, lap, best/last, km/h, rev bar, GO!/LAP/NEW RECORD.
- Traffic as ECS entities with lane changes and rear-end collisions.

Verified: builds warning-free (-Wall -Wextra -Wpedantic, GCC 13); ASan +
UBSan clean over full headless laps; screenshots checked at start line,
curves, crests, downhill, countryside, traffic. Not verified here: the Nix
build (no Nix in the sandbox) and interactive play/feel with a real
display and keyboard.

## Release tags: candidates (not tagged yet)

Nothing is tagged so far. Survey of the history up to 675d884 (321
commits, 2026-10-01 .. 10-06), to come back to: pick tags, possibly
rewrite history to set VERSION at those points, or fork off a software-only
line. Version numbers below are only a proposal. Every candidate was built
in a clean worktree (RelWithDebInfo, -Wall -Wextra -Wpedantic): no
warnings, `--screenshot --frames 600` renders, unit tests as noted.

| Tag | Commit | # | What it is |
|-----|--------|---|------------|
| v0.0 (optional) | d66c91a178b957d7296a1cbe5e4b6aa0bcb7b103 | 1 | "Bitmap Racer" initial skeleton (~1k lines); only as a root |
| v0.1.0 first playable | 64fda32abd10f9b8ec3acd385ba7e1ceb92cd251 | 13 | the rewrite: correct projection and hill occlusion, sprites, parallax sky, HUD with lap timing, traffic; no tests yet |
| v0.2.0 first real game loop | a3c752103c1f5b2951162290a8bbc52a187b847b | 44 | end of day 1 (rounds 2-5): gamepad + rumble, six zones Europe/USA, weather, rails and cliffs, synthesised sound, mirror, horn, nitro, crashes, mini map, fuel and gas stations; tests pass. The next commit (824869d2d1c929961b2825bc750b67bab48be254) adds VERSION = 0.1.0-dev |
| v0.3.0 feature-complete core | 5feca792c67b8231e42acc0e3f2f7f96fa4df1e5 | 96 | round 12, end of day 2: jumps, San Francisco, forks, 15+ countries, dealers, motels, hospitals, truck stops, car wash, saved laps and choices, camera views, radio, police, handbrake, reverse, desktop integration; tests pass |
| v0.4.0 ports | 72ca106dcc2c2ce7726d2664e101cd913db986ec | 110 | round 14: web (Emscripten), Windows, Android, R36S/PortMaster, touch controls; tests pass |
| v0.5.0 | bb66bf657c6de32aa9d8a1645269db719c4ee344 | 128 | round 18: day and night, attract mode, all cars drivable, Grand Tour, oncoming traffic, gameplay options, wide screen; tests pass |
| v0.6.0 last stable pure software | 22f0782ad4a5063bbd15813070e372111576c495 | 155 | end of day 3, last commit before the Grok sessions: movie cars, tunnels, bridges, trains, animals, taxi fares; every commit up to here builds and passes the tests |
| (skip, or "last SDL-only") | 6d2258dc9ce2307809ad9ecbf734ecca320445b4 | 183 | last with pure software presentation (e48be51571c3f408c45d7acc5689d1e0bfe431b7 adds the GL present next); has Grok's menus, HD, debug menu; tests pass |
| (skip) | 7579ced0abeaf5b4460cc99e02309df04738a06f | 217 | last software-only scene renderer (914b5cc595fcbd87a50c888a9397f34bc0ed42d4 starts GLES); test_daylight already fails |
| v0.7.0 GLES | 5488aab95cde688a6ee357220a04ce8d05646865 | 318 | GLES2 renderer at parity, GPU HUD and mirror, profiler, README screenshots regenerated; test_daylight fails |
| v0.8.0 or untagged | 675d884085140d5cc7ece1c214c5e36ef242115c | 321 | pause menu overhaul, rebindable controls |

Notes for the rewrite:
- Eras by author: Claude 10-01 .. 10-04 (rounds 2-18; rounds 2-7 were
  bundles 003.1 .. 008.1), Grok from 53950f9f1f8404d4024dfbd1d0a0af2a8ec03508
  (10-05 16:22) to just before 370263bd56b037578419710934dca06d5eef7d14
  (10-06 17:49): menus, HD, GL present, cliff/fog work, the GLES renderer;
  then Claude again.
- Grok commits that do not build alone (each fixed by a follow-up; squash
  them into the commit they repair so bisect works):
  8e458608c14970bb9aa51b1978829b00263a6b1c (fixed by
  48223fec9ae7542bfb34a0615f4bdbecd40d84b0),
  b5dafab22e1428688d792d8247027b1046ac4b2f,
  2819ba072feed9409906c4ff901f8bb9323cd121,
  4cea7ac878c2ed93355b31c2bc425838cf56bf08,
  9074ad3c36ebfa5e05bf8d49dc79e2064e81e602,
  5a37d6aa88450f6f641882615210a5cc62355397 are such fixes; the commits
  just before them are the broken ones (not each verified).
- test_daylight (midnight stars / sun_amount) starts failing between
  6d2258dc9ce2307809ad9ecbf734ecca320445b4 and
  7579ced0abeaf5b4460cc99e02309df04738a06f, likely the night/fog commits
  a03b48b3c34f8f5b43e3d969156b9fb866a417ac /
  fa4a816ef76c57fa2175d10663afacbcb77d3659; not bisected.
- Commit dates are out of order (d66c91a178b957d7296a1cbe5e4b6aa0bcb7b103
  is dated 11:35, its successors from 09:42): the history was rebased once.
- Natural fork point for a software-only line:
  22f0782ad4a5063bbd15813070e372111576c495 (or
  6d2258dc9ce2307809ad9ecbf734ecca320445b4).

## Open work / ideas

- Play-test handling and tune: grip values per zone (rain 0.8, snow 0.7),
  traffic density and speeds, scrape drag, centrifugal force.
- Listen to the sound on real hardware and tune the mix (gains are in
  `Synth::render`; the tests pin the relations, not absolute levels), the
  radio's songs, thunder and siren included. Ideas: traffic whoosh / Doppler,
  tunnels with reverb, more songs.
- Real gamepad test; rumble strength tuning.
- Night stage with headlights; tunnels.
- Police: traffic pulling over for the siren; fines on the lap time instead
  of only the stop.
- Lap records per car or per route in `laps.tsv` (all the data is there).
- Uphill / downhill car sprite frames; tyre smoke when skidding.
- Camera pitch / horizon shift with slope (OutRun style).
- Branching stages, as in OutRun; load tracks from a data file.
- Manual gearbox instead of the virtual automatic gears.
- Smarter autopilot (dodge traffic, brake for grip); smarter traffic; turning
  frames for cars in bends.
- Country entry signs at the zone borders.

## Open questions

None at the moment.

## SDL3 migration (handoff)

- The native game (CMake, `nix build`, dev shell) is on SDL3 (`find_package(SDL3)`,
  `SDL3::SDL3`). Software and GLES headless renders checked; ASan/UBSan/TSan
  runs and the unit-test failures seen after the port still need a look
  (the failing checks are world/track/HUD logic, not SDL).
- Cross builds ported to SDL3 too (`nix/{windows,android,wasm,r36s}.nix`, `mk/`): all
  `.#kurvenrausch-*` packages build. SDL3 source is `pkgs.sdl3.src` (flake inputs
  dropped); Windows uses nixpkgs' MinGW SDL3 (DLL is in `.out`); R36S bundles an
  SDL3 built against the eoan sysroot in `libs/` (Kurvenrausch.sh sets
  LD_LIBRARY_PATH). Not run on a device, in a browser or on Android hardware.
