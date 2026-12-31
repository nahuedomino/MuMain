# MU Volta fork

The `muvolta` branch is an upstream MuMain release tag plus the MU Volta patches, one commit each (until 2026-11-16 it was called `mucobra`, and the releases up to 1.42.1 are tagged
`mucobra-v*`; the client packaging tries `muvolta-v*` first, then `mucobra-v*`):

- `fix(effects)`: Greater Damage shows only its red weapon sparkles; the swirling aura is for Greater Defense.
- `feat(items)`: Reset Fruits take back 500 stat points (they never add points).
- `fix(cash-shop)`: every category is clickable and the page count matches the items.
- `feat(control)`: `duel` command for the developer control socket (only in builds with `ENABLE_CONTROL_SOCKET`, never in player builds).
- `fix(text)`: the leave-guild prompt no longer mentions a WEBZEN.COM password.
- `feat(options)`: Gameplay option "Allow Killing Party Members" (off by default); while off, normal and Ctrl-forced attacks skip party members (duels, guild wars and the Cursed Temple keep their rules). Area damage is decided by the server.
- `fix(letters)`: receiving a letter shows a system message again.
- `feat(shop)`: VIP Ticket (15 days) 14/170 and (30 days) 14/171 in the item data (character card model), sold in the in-game shop; the server's mu-volta-plugins handle using them.
- `fix(duel)`: leaving the arena also closes the duel score window (OpenMU 0.10.1 sent no duel end after a duel won on score). The duel answer's byte-order swap for 0.10.1 was reverted when the server moved to OpenMU 0.11.0 (2026-11-14).
- `feat(party)`: a compact health bar over every visible party member (not yourself): dark frame, fill green/amber/red by health, eased between the server's 10% steps; hovering shows name and percent. Members are found by name each frame, because the cached party index was only resolved on some input paths and the bars rarely showed.
- `fix(options)`: Automatic Attack defaults to on when the server sends no explicit choice (OpenMU seeds new characters with a zeroed key configuration).
- `fix(models)`: always load the original S6 player bodies and hide the "S6 player models" option, because the improved bodies break unequipping a set after switching characters.
- `fix(combat)`: a knockback (server position packet 0x15) keeps the attack or skill animation instead of resetting to the stand pose, and the hero's slide to the new tile keeps a skill held on the right button casting (Evil Spirit, Triple Shot...), like auto-attack.
- `fix(logout)`: Exit Game, Switch Character and Select Server only send the request and keep the game running; the server (mu-volta-plugins "Safe log out") refuses during PvP combat and counts down 5 s, and its answer exits or switches. The buttons don't lock the hotkeys, so the player can chat, open the inventory and pick up items during the countdown or after a refusal. The exit answer clears the reconnect session. Needs the server plugin; an old server answers at once.
- `fix(skills)`: self-Teleport waits for server-confirmed animations, cannot cast during transit or its post-landing recovery (2 s; 1.5 s since version 1.50.0, 1 s since 1.51.1, matching the server plugin), and shows a top-to-bottom cooldown shadow in all themes. Wizard area casts retain the explicitly aimed opponent so the server can allow PvP opening hits without enabling attacks on unrelated bystanders.
- `fix(follow)`: the Command window's Follow runs wherever the mouse is; a background client's last cursor position over the HUD stopped its follower.
- `fix(follow)`: Follow and the MU Helper no longer run together (a player's client froze when the helper was turned on while following, reported 2026-12-22): starting the helper stops following with a system message, and Follow (Command window or Alt+right-click menu) is refused while the helper runs (`FollowStoppedByMuHelper`, `FollowNeedsMuHelperOff`, en/es/pt). Following sent a walk and ran the path finder on every frame; it now sends one only when the last walk ended or the followed character moved more than 2 tiles from where that walk was planned for (`GameLogic/Automation/Follow`), as the elf's bow approach does.
- `fix(macos)`: `NSAppSleepDisabled` in Info.plist, so macOS doesn't nap a background client.
- `fix(render)`: a covered or minimized window skips the swapchain wait and the drawing and runs the game at 25 fps; on macOS such a window waited up to a second per frame, so a follower in another client crawled.
- `fix(render)`: the game loop waits at most 100 ms for a free swapchain texture (`Render/Renderer/PresentedFrameFences`), then skips the frame and logs "frame(s) skipped: the GPU didn't finish a frame within 100 ms". SDL's own wait (`SDL_WaitForGPUSwapchain`, `SDL_WaitAndAcquireGPUSwapchainTexture`) has no limit, and on Metal it spins: an AFK client left in the background froze for good (no pings, so the server dropped it after 2 min; no MU Helper, so its party died), reported 2026-12-23 with video, Mac and Windows.
- `fix(render)`: the AFK freeze that 1.51.32 didn't fix (reported again 2026-12-23 ~18:00 CET, 3 macOS clients). The game rewrites the guild-mark texture once per player shown, every tick, also while frames are skipped, and only a drawn frame emptied that upload queue: it grew by about 1 GB in half an hour, and the first frame drawn on return uploaded every copy into a new version of the texture (1.7–2.6 GB more), which took minutes or never ended. The queue now keeps one update per texture (`Render/Renderer/TextureUpdateQueue.h`).
- `fix(render)`: on macOS, a window the system still calls visible but doesn't show (display asleep, screen locked) waited up to 1 s per frame for a swapchain texture (`[CAMetalLayer nextDrawable]`), so the game loop and MU Helper ran at about 1 turn per second. After a miss that slow, the renderer stops asking for 5 s and the loop runs at 25 fps like a window out of sight; it logs "no swapchain texture within N ms: frames skipped for 5 s" (`Render/Renderer/DrawableBackoff`).
- `fix(render)`: the memory leak of 1.51.32 and 1.51.33 (reported 2026-12-23 by several players: 6 GB with one client, a slow PC frozen within 2 min; live macOS clients at 8-16 GB after hours). The fences of presented frames went back to SDL the moment their frame finished, but SDL reclaims a finished frame during the next submit, after it took a fence from its pool (last given back, first handed out) and reset it: the frame never counted as finished, its buffers stayed in use, and later frames got new copies (64 MB vertex buffers). Same on Metal, Direct3D 12 and Vulkan; slow GPUs hit it every frame. A fence seen finished before a presenting submit now goes back after it (`PresentedFrameFences::FinishedBeforeSubmit`, `ReleaseAfterSubmit`). Checked: two clients in busy maps stayed at six 64 MB blocks (1.8 GB), where 1.51.33 clients of the same age had 26-30.
- `fix(trade)`: the question "<name> would like to trade with you" closes when the server answers the request itself. The server (OpenMU `fix/trade-request-timeout`) declines a request that isn't answered within 10 s; before, both players stayed in the request, and neither could trade with anyone, until the requested one answered (reported 2026-12-23).
- `fix(chat)`: the chat field stops taking characters (typed or pasted) once the message would not fit the chat log's two lines after the hero's name; the log clipped the rest of the second line for every reader. Applies to normal, party, guild, gens and whisper input (the 60-character cap stays as the upper bound).
- `feat(bosses)`: a health bar over every boss in view, seen by every nearby player and not only the attacker, in the party bars' style (80 px): the remaining health over it rounded down (850, 8.5k, 35k, 1.2M), the fill green, amber below half and red below a quarter, eased between updates. Data from the MU Volta server's C1 0E FA 03 (mu-volta-plugins "boss health bars": object id, current and maximum health; after hits at most 4 a second, and every 2 s); hidden 6 s after the last update. The selected boss's bar at the top follows the same updates. Old servers send nothing and nothing changes.
- `feat(bosses)`: the top 5 damage dealers of the boss in view in the top-right corner, left of the party list ("Boss damage", `N. Name  34.2k`, the leader red, the own line gold and shown under the top 5 when lower; with several bosses in view, e.g. the 5 Red Dragons, the one the hero has the most damage on, else the nearest). Data from the MU Volta server's C1 FA 04 (mu-volta-plugins "boss damage ranking", every second; since 2026-12-06 the single player with the most damage gets the drops and a player who dies loses its damage); hidden 3 s after the last update. Old servers send nothing and nothing changes.
- `feat(pvp)`: PvP mode. Ctrl+S or `/pvp` switches it (`/pvp on`, `/pvp off` set it); while on, a click or skill on another player attacks as if Ctrl were held, except on party members and the own guild; a red "PvP Mode" badge under the map name; a system message on each switch; off at every login (join map server). Ctrl+S no longer opens the personal shop with the inventory open (S alone still does). Client only.
- `fix(reflect)`: the Summoner's Damage Reflection (Reflect) goes on the Summoner only, whatever is selected (2026-12-03, replacing the party-member cast of 1.48.2: "Reflect bots" buffed a main DK or DL before Castle Siege or PK). It is no longer cast through a party card, and the MU Helper checks it on the Summoner, so a party member without it doesn't make it recast on every round. Its buff reflects at most 40 % (`Buffs/Buffs.json`, was 60 %). Server side: mu-volta-client `server-sql/reflect-self-only.sql` (TargetRestriction Self, maximum 0.4).
- `fix(pets)`: the Dark Horse tooltip shows its damage absorption as 10 % + 0.3 % per horse level (at most 25 %), like the MU Volta server (server-sql `dark-horse-absorption.sql`); the original client showed (30 + level) / 2 %. Version 1.51.0.
- `fix(shop)`: the cash shop's empty gift tab next to Storage (drawn into `Ingame_shopback.jpg`; the shop sells no gifts) is covered by two pieces of the leather right of it, in all three themes. The Update Information button stays: it asks the server for the W Coin again. Version 1.51.1.
- `feat(ui)`: zen prompts (trade, personal store price in zen, vault deposit and withdrawal, castle withdrawal) show the typed amount under the field as the inventory writes zen ("10,000,000" in its colour), so the zeros don't have to be counted (`GenericDialogConfig::InputField::showZenAmount`). Version 1.51.1.
- `feat(shop)`: the personal store price takes at most 1000 pieces of a jewel (or other item) and 1,000,000 account coins, as the server's `PlayerShopCurrenciesConfiguration` allows: a larger typed amount becomes the maximum, shown under the field ("Max. 1,000"). The currency button names the chosen currency like a drop-down ("Zen ▼", "Bless ▼"), in the legacy theme in the gold of OK/Cancel. Version 1.51.2.
- `feat(ui)`: the character window's Pet button only for the Dark Lord (its window only has the Dark Horse and Dark Raven). Version 1.51.1.
- `fix(inventory)`: the classic and legacy themes hide the Magic Gladiator's helm and the Rage Fighter's gloves slot art; `.equip-slot.no-art` lost to the slot's id rule. Version 1.51.1.
- `feat(items)`: the names of the items on the ground always show, as if Alt were held; Alt no longer toggles them (it is held for picking an item under a monster, the Alt+1..9 macros and Alt+right-click).
- `fix(options)`: the UI Theme and Texture Pack rows are hidden in both option layouts and the client always starts with the default legacy (Season 6) theme and the original textures, whatever config.ini says (the modern theme isn't finished, the classic 0.97 one doesn't fit Season 6).
- `feat(chat)`: a /post (OpenMU and mu-volta-plugins send it as a normal chat line from the sender `[POST]`) is drawn in lavender text on the normal chat background (legacy/classic; modern: purple left border and lavender text; until 1.48.4 a solid purple background), both lines of a long one (`chat-line--post` in the three themes' `chat_log.rcss`).
- `feat(camera)`: the zoom lock starts off, so the mouse wheel zooms the Default camera without F10 (F10 still locks it), between the normal distance (the starting rung, F11's) and the farthest rung, and only while the cursor is off every window, the HUD and the RmlUi documents (the wheel keeps scrolling the chat log, lists and shop).
- `fix(items)`: an ancient item's tooltip lists its set's options greyed out when fewer than two of the set's items are worn; before, it showed only the "Set Item option info" heading (the list came only from the worn sets). The item tooltip snapshot is re-recorded (314 items per hero).
- `fix(buffs)`: a buff whose values come from its caster (Berserker, Damage Reflection, Greater Damage...) shows the hero's own cast's values on its icon when the server sent none and the hero has a skill that casts it, instead of "?" and "The value depends on its caster". Our OpenMU didn't have MUnique/OpenMU#1476 (the extended C1 07 with the values) until image mv17, so every caster buff showed "?"; since then the server's values win and this covers older servers. No note: a party member's cast (Damage Reflection) may have other values, which the client can't know. Buffs from others the hero can't cast keep "?". Version 1.50.0.
- `feat(skills)`: the Innovation and Weakness skill tooltips say what they do with the hero's energy, as OpenMU computes it: "Target's defense -36 %" / "Target's physical damage -29 %" and "Against players: -25 %" / "-19 %" (Innovation 20 % + energy/90, at most 64 %, players 12 % + energy/110, at most 48 %; Weakness 4 % + energy/58, at most 73 %, players 3 % + energy/93, at most 46 %). Texts in `Data/Buffs/BuffTexts.json` (copy to the client data). Version 1.50.0.
- `feat(items)`: healing, elite healing and complex potions wait the server's 2 s health potion cooldown (the Apple 0.5 s) before the client sends the next one, and their Q/W/E/R slots show the cooldown wipe of the skills (1.50.1). The server doesn't send the cooldown, so `GameLogic/Items/HealthPotionCooldown` keeps the same clock from `SendRequestUse` (server-sql `rf-pvp.sql`, OpenMU `Player.HealthPotionCooldownUntil`).
- `feat(skills)`: Chaotic Diseier costs 25 AG (no 0.5 s wait since 1.50.1), Dragon Roar costs 40 mana (15 AG until 1.51.5, Skill.bmd's 30 AG since, `dragon-roar-ag-30.sql`), Sleep and Sleep Strengthener cost 60 AG and wait 10 s (1.50.1), Fire Slash deals 64 instead of 80 (1.50.1), Ice Arrow costs 30 AG and Ice Arrow Strengthener 36 (`ice-arrow-ag.sql`), Multi-Shot needs level 220 like its crystal (`multi-shot-level.sql`; since 1.51.1 also Strike of Destruction, Expansion of Wizardry, Recovery, Flame Strike, Gigantic Storm and Chaotic Diseier, `skill-level-220.sql`), as the server charges (server-sql `chaotic-diseier-pvp.sql`, `rf-balance.sql`, `sleep-ag-cooldown.sql`, `skill-balance-1201.sql`; OpenMU `SkillCooldowns`). `Skill.bmd` is encrypted, so `GameLogic/Skills/MuVoltaSkillOverrides` changes them after it loads (not in the editor). Version 1.50.0.
- `feat(combat)`: a player killer from the second kill on (red name, `PVP_MURDERER1`) can be clicked or aimed at with an area skill without Ctrl; the original client waited for the third kill (`PVP_MURDERER2`). One kill (orange) still needs Ctrl. Version 1.50.0.
- `feat(skills)`: Sleep can target players wherever an attack would (Ctrl, a red player killer, a duel); before, only in duels and the PvP events. The server keeps it at most 5 s in PvP and gives 5 s of immunity after it (OpenMU image mv17 + `sleep-pvp.sql`). Blind keeps the original rule. Version 1.50.0.
- `feat(helper)`: the MU Helper's "PvP Counterattack" fights back at players; before, it only switched to a monster that attacked the hero and never targeted a player. `GameLogic/Combat/HeroAggressors` notes a player's attack or hostile skill aimed at the hero (not buffs, heals or Teleport Ally) and counts it when the hero takes damage within 1.5 s; such a player stays an attacker for 1 minute (OpenMU's self-defense). With the option on, the helper attacks the nearest one in hunting range (any range with long distance counterattack) before monsters, never a party member, and needs no Ctrl for him. Version 1.50.0.
- `fix(character)`: the character window adds the Elf Soldier buff as the MU Volta server gives it, 25 + level/18 to damage and to defense with the level counted up to 180 (`GameLogic/Buffs/ElfSoldierBuff.h`, server-sql `elf-soldier-buff-1204.sql`); the original client showed 45 + level/3 damage and 50 + level/5 defense (Mutizens/MuMain#1115).
- `feat(skills)`: a fully charged Nova is released at the character under the cursor, as if the right button was let go when the server's last (12th) stage arrives (`GameLogic/Combat/SkillAim::ReleasesNovaAtFullCharge`, `ReceiveSkillCount`). The server fires a full Nova without a target, and the MU Volta area PvP rule only lets area hits reach an aimed player, so outside a duel a full Nova never hit players. Needs OpenMU image mv40 (waits 1 s at full charge for the release). Version 1.51.13.
- `fix(helper)`: the MU Helper casts the Summoner's books (Explosion, Requiem, Pollution) while the client is in the background. Its check before the cast aimed them at the ground under the cursor (`CanExecuteSkill`): in range while the window had focus, a stale tile after switching to another window, so the book was never cast. They are now checked after aiming at the monster (`GameLogic/Automation::IsCheckedAfterAiming`, `CMuHelper::Attack`). Reported 2026-12-09. Version 1.51.15.
- `fix(helper)`: the MU Helper's PvP counterattack works against OpenMU. A hit on the hero confirms the players who aimed at it within the last 1.5 s, but it also required the hit packet's top ("success") bit, which OpenMU never sets, so no attacker was ever confirmed and the helper didn't fight back (reported 2026-12-11). A hit with damage or shield damage now confirms. OpenMU sends the hit about 1 ms before the attacker's packet, so the counterattack still starts on the second hit; a same-hit confirmation was tried and didn't work in game. Version 1.51.19.
- `fix(effects)`: Expansion of Wizardry's aura ends when its owner character is deleted. Other clients delete a teleporting character (the server takes it out of view for 1.5 s) and the pink aura stayed at the old position for its whole life; the caster's own view was fine. Upstream has the same bug.
- `fix(window)`: no exclusive fullscreen. The Options "Fullscreen" mode switched the monitor to the chosen resolution, so every alt+tab blacked the screen for about 3 s both ways (SDL minimizes an exclusive window on focus loss and puts the desktop's mode back), and with several clients open a tester's screen once stayed black until a reboot (reported 2026-12-10, with video). The mode row offers Windowed and Borderless only; a config.ini with `Mode=Fullscreen` (or the old `Windowed=0`) loads as Borderless (`GameConfigValidation::WithoutDisplayModeSwitch`), and `SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS` is off so a borderless client stays on screen behind the window alt+tab brings up. The log notes when the window goes out of sight and how long it stayed ("Window in sight again after N s"), to match reports of a slow return. Version 1.51.16.
- `fix(inventory)`: an item equipped with a right-click that the server refuses goes back to its slot. The held item was made without its grid (`CInventoryActionController::TryEquipItem`), so `BackupPickedItem` couldn't put it back: e.g. a Dark Knight right-clicking a shield next to a two-handed weapon lost the shield from view, and the next click sent a move from storage 255 that OpenMU didn't answer, so the character couldn't move until a character switch (tester video 2026-12-10; OpenMU mv43 also answers such a move). Upstream has the same bug. Version 1.51.17.
- `fix(inventory)`: opening the expanded inventory never picks up one of its items. Each page's grid kept its hover state and hovered cell while hidden, so the release of the click that opened the window (the inventory's expand button) picked up the item last hovered there, ready to fall on the ground with the next click. Opening now forgets them (`CInventoryCtrl::ForgetPointer`, `CInventoryExtension::Show`). Reported 2026-12-10. Version 1.51.18.
- `fix(hud)`: while the PvP Mode badge shows under the map name, the elf's arrow count and the pet / summon health frames start below it (`#pets.pvp-mode #pet_column`, legacy and modern themes); they were drawn under the badge. Reported 2026-12-10. Version 1.51.17.
- `feat(character)`: the character window (C) adds the Elf's Greater Damage and Greater Defense on the hero to the damage (physical, wizardry, curse) and defense lines, coloured as buffed, with the values the server sends in the extended C1 07 (`HeroGreaterBonus`; the value comes from the caster's energy). Without a sent value nothing is added. Requested 2026-12-10. Version 1.51.17.
- `fix(combat)`: an Elf with a bow who clicks a monster beyond the bow's reach (6 tiles; easy to do with the camera zoomed out) sends the walk into range to the server, like a melee approach, and then shoots. The client walked her there on its own, so the server kept the old tile and she snapped back and forth between the two spots. Reported 2026-12-13. Version 1.51.20.
- `fix(combat)`: the Elf's bow approach sends its walk once instead of every frame. With auto-attack or a held button the approach re-entered `Action()` every frame (short paths set `MouseUpdateTimeMax` to 0) and each `SendMove` restarted the server's walk before its first step, so the server stood still while she walked on; past 5 tiles the server rejected the walk ("Walk start position mismatch", speedhack score) and pulled her back. An approach whose path ends on the tile she is already walking to isn't sent again. Reported 2026-12-14 with a recording; server log 10:28-10:29 UTC. Version 1.51.21. That check compared path ends, which shift with every tile walked (the first tile in bow range, or the 15th step past `MAX_PATH_FIND`), so the walk still went out every few frames (server log 13:07-13:08 UTC, 18 rejected walks): since 1.51.22 the approach keeps its walk while it heads for the same target and that target moved at most 2 tiles; a new walk goes out when the walk ended, the target changed or it moved away. Version 1.51.22.
- `fix(ui)`: the vault pin keypad (legacy and modern themes) centres the digits in its 18dp keys; they kept `.btn`'s 30dp line-height and sat low. Upstream has the same bug.
- `fix(helper)`: the MU Helper windows (legacy theme) fit their texts. English and Spanish labels that ended in ".." or ran out of their frame are shorter (Save/Reset, Guardar/Reiniciar, Jewels/Joyas, "Buff All Party Members"/"Buffear a todo el grupo", "Recast every"/"Repetir cada" before the seconds field...), and the Spanish machine translations are fixed ("Fiesta" is now "Party" everywhere, "Estafa", "turbas", "Establecer elemento"...; `Game.en.resx`, `Game.es.resx`). The Party page's interval label no longer runs under its number field, and its labels and pane headers clip with ".." like the config window's (`mu_helper_detail.rml`). The number and item-name fields are dark input wells instead of native's bright plates, the selected extra item a gold bar instead of a white one, and the row of '_' under "Range" is gone (`mu_helper_common.rcss`, `mu_helper_config.rcss`, `mu_helper_detail.rcss`). A pet name wider than its health frame ("Guardian Angel", "Ángel custodio") starts at the frame's left edge instead of being cut off by the screen (`item_endurance.rcss`). Text audit (`rml_text_layout_tests`, legacy config window, 1024x768 at 75 %): truncated labels 17 -> 1 in English and 33 -> 1 in Spanish ("Combo" doesn't fit its 27 units). The rcss/rml files are in mu-volta-client `client-data/`. Reported 2026-12-13 with screenshots. Version 1.51.20.
- `fix(helper)`: the MU Helper detail panes' tabs ("Auto Potion", "Heal Support", "Buff Support") are 88 units wide instead of native's 65, so their captions sit inside the tab; the Obtaining tab's extra-item list is 148 units wide and its selected bar stays inside the list frame; the "Used extension function / No extension in use" box is gone (native's note for the paid MU Helper extension, which MU Volta doesn't have; legacy and modern themes). Reported 2026-12-14 with screenshots. Version 1.51.21.
- `fix(items)`: boots show no "Moving speed" line (Scale Boots +1 showed "Moving speed: 8"). MU has no moving speed stat for boots: a character walks, or runs from +5 boots; the item data's walk speed is no longer put in the tooltip (`ItemTooltipValues.cpp`), the movement still reads it. Recorded tooltips: the 34 boots (group 11) changed. Reported 2026-12-13. Version 1.51.20.
- `feat(render)`: D3D12 runs on drivers without Resource Binding Tier 2 or shader model 6 (Intel Haswell and Broadwell, e.g. a Surface Pro 3's HD 4200). The device asks SDL for `SDL_PROP_GPU_DEVICE_CREATE_D3D12_ALLOW_FEWER_RESOURCE_SLOTS_BOOLEAN` (our shaders use at most 2 storage buffers per stage; `ValidateShaderReflection.cmake` keeps it at most 4) and offers DXBC (shader model 5.1, fxc, `src/shaders/compiled/*.dxbc`) after DXIL, so modern GPUs keep DXIL. Shader compilation ON on a Windows host needs fxc from the Windows SDK; other hosts copy the checked-in DXBC. `muvolta-release.yml` keeps the Windows runtime as a workflow artifact on manual runs (no release). SDL 3.4.8's own D3D12 blit shaders are DXIL only, so `SDL_BlitGPUTexture` and mipmap generation crashed on such devices (GTX 550 Ti test, 12 Dec 2026): `cmake/patches/sdl-3.4.8-d3d12-dxbc-blit.patch` backports SDL's fix (libsdl-org/SDL 52cea907e, DXBC blit shaders, not in a 3.4.x release) to a copy of `SDL_gpu_d3d12.c` and `D3D12_Blit.h` in the build folder (`cmake/PatchSourceCopy.cmake`; the submodule stays unmodified). Drop it with an SDL release that has the commit. RmlUi's SDL_gpu renderer had no DXBC shaders either, so such devices drew no UI (GTX 550 Ti, same day): `cmake/patches/rmlui-sdl-gpu-dxbc.patch` adds DXBC after DXIL to a build-folder copy of `RmlUi_Renderer_SDL_GPU.cpp`, with `src/shaders/rmlui-dxbc/` (fxc SM 5.1 of the submodule's 12 shaders; compile them again when RmlUi's shaders change, `test_rmlui_sdl_gpu_dxbc.cmake` notices a shader added or removed). Tested 2026-12-13 by two players: a GTX 550 Ti (NVIDIA 391.35) and a Surface Pro 3 (HD 4200) start and play. Version 1.51.21.
- `feat(monsters)`: Christmas Tree NPC 700 (kind `other`, Devias), drawn with Santa Village's decorated tree, `Data/Object63/Object11.bmd` (`han_xtree`, map object type 10 of world 63), in the new NPC slot `MODEL_NPC_CHRISTMAS_TREE`; its textures load from `Data/Object63/` on any map. About 6 tiles tall and 4.5 wide at scale 1; no shadow, no outline, and Santa Village's coloured lights around it (separate map objects) are not drawn. `Monsters.json` and `Models.json` are in mu-volta-client `client-data/`.
- `feat(market)`: the global market (unreleased). Y opens it from anywhere (C1 FB 01; the window opens on the server's C2 FA 06), and talking to the market clerk (NPC 547) opens it with the inventory: Search (name, category, sort, currency, for my class, excellent, ancient; 20 rows a page, a row's tooltip on hover, Buy sends the price shown; the viewer's own listings show "Yours" instead of Buy, from the page's trailing byte per row, 1 = own, absent on older servers), My listings (Cancel), Sell (drop an inventory item on the box, which shows it as the inventory draws it, live 3D in its cells, with its tooltip, price in Zen or Bless/Soul/Chaos/Life/Creation, fee and 5 % tax shown; the inventory opens with the tab; "Announce with /post", off by default, sets the list request's trailing flags byte to 0x01 and the server runs the player's /post) and, at the clerk only, Collect (Collect all). The opening's first body byte is flags: 0x01 at the clerk (Collect), 0x02 listing allowed here (Sell, also on the Y key away from the clerk when the server allows it); away from the clerk a line at the bottom says what needs the clerk. A price may have a second part in another currency (FB 03 ends with price2/group2/number2, 0 = none; FB 04 echoes both amounts; FA 07/08 send 7 bytes a row after the rows, FA 0B the second part and its payout), shown as "1 Bless + 1 Soul"; the fee follows the zen part, the tax is per part. A bought item waits at the clerk (Collect, status 5 Bought), so buying needs no inventory space. Result codes show in the window, or in the chat while it is closed; the server tells the seller of a sale in its own system message (and reminds of uncollected sales at login); the client prints nothing for FA 0B and only refreshes an open window (My listings, and Collect at the clerk). Requests go out at most every 350 ms (the server drops closer ones). Every time a character enters the game, and whenever the player changes the UI language in the options while in game, the client tells the server its UI language (C1 06 FB 10 + the ISO 639-1 code, e.g. `es`; `zh-CN` sends `zh`), sent directly, not paced, so server texts such as the `/rename` messages follow the game language. Needs OpenMU `feat/global-market` (packets in `GameLogic/Market/GlobalMarketPackets.h`). Copy `global_market.rml` and the legacy/modern `global_market.rcss` into `mu-volta-client/client-data/`.
- `fix(ui)`: the prompts' text field (store price, trade and vault zen, castle taxes, friend names) shows what is typed after a vault or guild password prompt. The dialog switches one field between text and password; RmlUi rebuilds its widget and placed the new text only when the field changed size, so the text sat at the window's corner, clipped away, with the caret still in the field (`UI/RmlBridge/RmlInputFieldType`). Reported 2026-12-28, unreleased. Upstream has the same bug.
- `fix(chat)`: a whisper to a character who is offline or doesn't exist says so in red below it. The client had the offline case (C1 0C result 0, with the text "No users"), but OpenMU never sent it; result 2 (no such character) is a MU Volta addition, sent by OpenMU `fix/whisper-result`. Reported 2026-12-28, unreleased.
- `fix(kalima)`: Kalima's water covers everything the camera sees. It was a fixed square of 21 tiles around the hero, made for 4:3, so on wide windows and zoomed out it ended in straight edges at the screen's corners (`Render/Terrain/WaterGrid.h`).
- Upstream fixes picked onto `v1.51.0` with `cherry-pick -x` before the launch (2026-12-05 risk review); drop them at the next rebase if the new upstream tag has them: Beast Uppercut crash (`6d435d6c2`, `ede964a48`), whole skill list cleared (`d849966af`), vault list (`649c69bb6`), drop preview (`30e6bc40a`), party members' HP bars (`02230b8f4`), Jerint / Illusion Temple NPC dialog (`cf7bc6868`), unstaged vertices draw nothing (`4d6aa990f`).

Upstream `v1.40.0` ships seven former MU Volta patches (sven-n/MuMain#1027 to #1036: Metal bitmap rows,
party card support skills, walk vs. position glide, cash shop item models, the E5 guild request, the skinned
storage buffer rebind and the skill hotkey saves), so they were dropped from the branch.

Upstream `v1.42.0` ships the held direction skill aim (sven-n/MuMain#1031), extended to Electric Spike, Flame Strike,
Gigantic Storm, Lightning Shock and non-attackable characters under the cursor, so the fork's `fix(skills)` commit
was dropped. It also ships our defense-down debuff light color (sven-n/MuMain#1086), which was never on the branch.

## Release

Version 1.40.0 rebases the MU Volta patches onto upstream `v1.40.0`. The upstream Windows
build job is unchanged from 1.39.0. Both option-window overrides must include the new
Enhanced sunlight controls while keeping the S6-model row hidden. macOS uses the matching
upstream precompiled shaders; player builds keep the editor and control socket disabled.

Version 1.40.1 is a fork-only patch on upstream `v1.40.0`: a knockback keeps the attack swing and a held
right-button skill (`fix(combat)`), and Exit Game / Switch Character / Select Server wait for the server's
answer (`fix(logout)`). Deploy it before (or with) the mu-volta-plugins "Safe log out" handler, which counts
down 5 s and refuses during combat; with OpenMU's own handler the server answers at once, as before.

Version 1.41.0 rebases the MU Volta patches onto upstream `v1.41.0` (excellent options in the item data,
non-blocking connect with IPv6 and IPv4 side by side, Simplified Chinese UI). The upstream Windows build job is
unchanged. Fork changes: Exit / Switch Character / Select Server no longer lock the hotkeys (chat, inventory and
pick up keep working during the server's countdown or after a refusal); the duel byte-order patch for OpenMU 0.10.1
is reverted (the server runs OpenMU 0.11.0); the VIP tickets 14/170 and 14/171 for the in-game shop. Ship it with
the mu-volta-client shop script (Goblin Point store) and the server release of 2026-11-14.

Version 1.42.0 rebases the MU Volta patches onto upstream `v1.42.0` (stat-down debuff colors, Weakness and Enervation
cast colors, every pet's HP gauge shown, Chaotic Diseier impact only on attackable targets, auto-attack stops on a
character that can't be attacked, one graphics look file with the light moods, NPC talk from data). The upstream
Windows build job is unchanged (only the Linux job gained a port-like target build). No fork changes; the held
direction skill patch is upstream now.

Version 1.42.1 rebases the MU Volta patches onto upstream `v1.42.1` (shader formats from one table, desktop OpenGL
headers dropped from shared code; the upstream Windows build job is unchanged). Fork changes, all in the MU Helper
unless noted: "Buff Duration" recasts active buffs every "Time Space of Casting Buff" seconds (it was read the other
way round) and a refresh covers every buff and member; buffs and heals short of mana come before attacking (up to
5 s); a party heal held by a swing stays on the wounded member; the skill picker stands over the party list; the
BC/DS/Illusion Temple item prices follow the server's "MU Volta event prices (early game)" update (2,500 to 30,000
Zen at +1 to +8).

Unreleased (on `muvolta` after 1.42.1): `fix(follow)`, `fix(macos)` and `fix(render)` above, so a follower in a
background client keeps following (reported on macOS, 2026-11-15). 3,092 macOS Release tests pass. Ship with the next
client release.

Version 1.42.2 is a fork-only patch on upstream `v1.42.1` (same game data): the buff strip counts the hero's buffs
down, over each icon ("45", "9m", "2h") and in the tooltip, from the MU Volta server's buff duration packet
(C1 07 FA 01: effect, seconds; OpenMU `muvolta/v0.11.0` from `6046b0c55`). Older servers send nothing and the strip
looks as before. Copy `buff_strip.rml` and the legacy/modern `buff_strip.rcss` into `mu-volta-client/client-data/`.
Also in 1.42.2: the event schedule on the H key (`event_schedule.rml`, also in `client-data/`): a countdown to each
event's next start and today's starts in local time, from the server's C2 FA 02 answer (OpenMU from `e8cfb0472`), and listed on the F1 key page;
a party newcomer is buffed right away by the MU Helper; the shop script without lucky tickets, rings and wings
(mu-volta-client `client-data`).
Version 1.44.0 rebases the MU Volta patches onto upstream `v1.44.0` (1.43: settings, logs, macros and screenshots in
a per-user folder, `config.ini` created there from the one next to the game or from `config.ini.template`; the warp
list the server sends; Enhanced Movement, off by default; the Graphics Look window; 1.44: the ancient bonus in the item
data, GPU waits removed from texture uploads, VSync shown as on where it can't be turned off). The upstream Windows
build job only checks `config.ini.template` instead of `config.ini`; mu-volta-client's `build-client.sh` writes the
server address into both and sets the template's `[Client] Name` (the user folder's name). Our cash-shop fix is
upstream (sven-n/MuMain#1034) and was dropped. Fork changes since 1.42.2: the buff time only in the icon's tooltip; the
event schedule in a window in the shared frame (`window_shell.rml`, `event_schedule.rcss` per theme), dragged like the
options window, with a Close button, its starts rounded to the minute (14:00 showed as 13:59); entering the world
clears a pending item move (`EquipmentItem`), which blocked every move until a restart when its answer never came.
The start-up file list (`Data/Maps/Files/Shared.json`) has no `config.ini.template`: the S6 player bodies load without
reading `config.ini`. 3,221 macOS Release tests pass.
Version 1.44.1: a right-click on a VIP ticket of the shop (14/170, 14/171; `IsVipTicket`) uses it; it was missing
from `TryConsumeItem`, so the click went on to equipping and dropping ("This item cannot be dropped"). 3,221 macOS
Release tests pass.
Version 1.44.2: a right-click on a seal (13/43-45, 13/62-63, 13/93-94; `IsSealItem`) uses it, as for the VIP
tickets; the seals' item and buff tooltips say +10% experience (Wealth also +10% zen per drop, Healing +5% life
recovery), with the server's new seal values (mu-volta-client `server-sql/seal-effects.sql`); the shared texts only the
old seal tooltips used are gone and the tests that pinned upstream's seal texts skip them. The buff tooltip shows the
server's countdown first, so a refreshed or carried-over item buff shows the time left. 3,221 macOS Release tests pass.

Version 1.44.3: the seals stack (the server gives Ascension, Wealth and Healing their own sub types, +10% each), so
`Buff::TokenBuff` no longer hides one seal when another arrives; the buff tooltips of 29/30 (the seal effects OpenMU
sends) say +10%; Seal of Healing and the master seals show the seal aura; the seal texts say 1 hour and that they stack;
the in-game shop's package button says View (`ShopView`), since its dialog has Buy and the confirmations.

Version 1.44.4: the in-game shop has no Gift button, gift inventory tab, or gift and charge icons (they only said
"not supported"), and no developer lines (`FOR_WORK` is defined in our builds; the shop's are now behind
`MUVOLTA_IGS_DEBUG`); the seal tooltips name the seals each one combines with, and Seal of Healing also gives master
experience. These data files ship through mu-volta-client `client-data/` (its `tools/check-fork-data.sh`): the 1.44.2
and 1.44.3 seal tooltips never reached players because they didn't.
Later the same day (data only, republished as 1.44.4): the Seals of Ascension and Wealth and their master seals can go
into the vault (`storable` left at its default), matching the server, so a seal bought on the wrong character can move.

Version 1.44.5: login result 9 (`NoChargeInfo`) says the account is reserved until the Open Beta (en/es/pt). Before
launch the game servers require the "Beta access" attribute (mu-volta-client `tools/beta-gate`), and OpenMU refuses
accounts without it with that code.

Version 1.45.0 rebases the MU Volta patches onto upstream `v1.45.0` (Item Options in the editor, later seasons' map
files, the defense aura ends when its player is cloaked, our "swirling aura for Greater Defense only", which upstream
now ships, so our patch is dropped). Fixes from the upstream issue list, early game first:
the friend messenger and chat rooms connect to `ChatServerPort` (default 45980, OpenMU's chat server; was a
hard-coded 55980, so chat never connected: sven-n/MuMain#853); the MU Helper doesn't try to repair arrows and bolts
(#913); its extra item field stops at the 14 characters it can save (#585, `mu_helper_config.rml` of both themes, in
mu-volta-client `client-data/`); the own character can't be added as a friend (#887) and selling an equipped item says
why it isn't sold (#392), both with new en/es/pt texts; and sven-n/MuMain#1053 (open upstream PR, 5 commits): an item
dropped in the inventory lands on the cell under its first cell (was one cell up or left, #922).

Version 1.45.1: Enhanced Movement stays off and its option row is hidden in both option layouts (it doesn't work
well), like the S6 player models row. Other players see a Phoenix Shot cast (270) with its animation and effect
(upstream v1.48.0 ships the skill itself: sent like Dragon Roar, its own animation and the Season 6 effect).

Versions 1.45.2 to 1.45.4 gave Phoenix Shot its own animation, then a vortex of our own, then upstream's Season 6
drawing ported ahead of its release.

Version 1.48.0 rebases the MU Volta patches onto upstream `v1.48.0`, which ships Phoenix Shot (sven-n/MuMain#1174, so
our port and the 1.45.2/1.45.3 commits are dropped; only "others see the cast" stays) and sven-n/MuMain#1053 (the
inventory drop cell, our five commits dropped). Upstream also brings `$ping`, rented items that expire, map changes
that load across frames and map content packs, borderless fullscreen (Display Mode), anti-aliasing, a WebSocket relay
option (`Relay` in config.ini, empty by default), the Command window's stat breakdown, buff values in skill tooltips,
a trade change warning and a pick-up reply that can't be read no longer blocks pick-ups. The duel window's close on
leaving the arena moved into the new after-map-load steps of revival and teleport. `muvolta-release.yml` allows
`ncrypt.dll` like upstream's `ci.yml`.

Version 1.48.1 (fork-only, on upstream `v1.48.0`) adds `fix(chat)` above (2026-11-26, user: long messages lost their
end in the chat window). No game data or server change. The same release ships the Midgard-only server-select text
(mu-volta-client `client.conf`).

Version 1.48.2 (fork-only, on upstream `v1.48.0`) adds `feat(bosses)` and `fix(reflect)` above (2026-11-27/28):
boss health bars for everyone near a boss (needs mu-volta-plugins "boss health bars", live since 2026-11-27 23:37 CET)
and Reflect castable on party members (pairs with `server-sql/reflect-party.sql`, live since 2026-11-28 00:11 CET). No
game data change.

Version 1.48.3 (fork-only, on upstream `v1.48.0`) adds `fix(bosses)`: the boss health bar stands over the boss's head (head bone, or
the highest bone, times its scale; eased) instead of the generic 150-unit box, which put it in the middle of large
bosses (2026-11-29, user's screenshots of Kundun and a Balrog). No game data or server change.

Version 1.48.4 (fork-only, on upstream `v1.48.0`, 2026-11-30) adds `feat(items)` ground names, `fix(options)` theme and
texture pack, `feat(chat)` /post color, `feat(camera)` wheel zoom and `fix(items)` set options above. Game data shipped
in mu-volta-client `client-data/`: `Interface/RmlUi/option_window.rml`,
`Interface/RmlUi/themes/modern/option_window.rml` and `Interface/RmlUi/themes/{legacy,classic,modern}/chat_log.rcss`
(without the rcss files the /post lines keep the normal chat color). No server change.

Version 1.49.0 (2026-11-30) rebases the MU Volta patches onto upstream `v1.49.0`: Moss Merchant and gamble shop
buying fixed, a jewel the server refuses stays a normal held item, the keypad Enter sends chat, `/dance`, the FPS counter
no longer covers the map name, wings above 255 decode, buff tooltips list item buffs' values (upstream #1212; our seal
`description`s still win, and our C1 07 FA 01 countdown still comes before upstream's timer). The upstream Windows build
job is unchanged. Conflicts: only the seal descriptions in `Buffs/Buffs.json` (kept ours). Fork change: a /post is
lavender text on the normal chat background in legacy and classic (as modern; 2026-11-30, user: the purple line was too
intrusive for trade chat). Game data: mu-volta-client `client-data/` (`Buffs/Buffs.json`, `Items/Group13_Helper.json`,
`chat_log.rcss`).

Version 1.50.0 (2026-12-01) rebases the MU Volta patches onto upstream `v1.50.0` (render and lighting refactor with
extension points for Enhanced graphics, a folder of resx files can override the texts, a hidden system notice still
releases a pending item use; same game data as 1.49.0). No conflicts; the upstream Windows build job is unchanged. Fork
changes since 1.49.0: caster buff icons show the hero's own values without server values, Innovation/Weakness tooltips,
Chaotic Diseier and Dragon Roar costs, red player killers without Ctrl, Sleep on players, 1.5 s teleport recovery, the MU
Helper's PvP counterattack against players. Game data: mu-volta-client `client-data/` adds `Buffs/BuffTexts.json`.

Version 1.51.0 (2026-12-04) rebases the MU Volta patches onto upstream `v1.51.0` (optional longer zoom-out and
Ctrl + wheel zoom with the zoom ladder as data, master buffs sent as effects of their own no longer stay on, wizard area
skills send an explicit target key, a monster whose files arrive after its spawn stands in until they do, UI models
tone mapped like the scene). Two conflicts: `ClassAttack.cpp` (upstream's `GetExplicitAttackTargetKey` replaces our
`GetAimedAttackTargetKey` in the wizard area casts; same rule) and `DefaultCamera.cpp` (our wheel range and UI check on
top of the ladder from `Data/Camera/PlayerZoom.json`). The upstream Windows build job is unchanged. Fork changes since
1.50.1: `fix(reflect)` Summoner only, at most 40 % (game data: `Buffs/Buffs.json`, also in mu-volta-client
`client-data/`), Ice Arrow 30/36 AG and Multi-Shot level 220 in the skill tooltips, `fix(pets)` Dark Horse absorption.

Version 1.51.1 (2026-12-04) is a fork-only release on upstream `v1.51.0`: teleport recovery 1 s (server-sql
`teleport-cooldown-1000.sql`), the level 220 skills show minimum level 220 (`skill-level-220.sql`), the shop's empty
gift tab is covered, zen prompts show the typed amount as "10,000,000", the Pet button only for the Dark Lord, and the
classic and legacy themes hide the Magic Gladiator's helm and the Rage Fighter's gloves slot art.

Version 1.51.2 (2026-12-04) is a fork-only release on upstream `v1.51.0`: the personal store price field takes at most
1000 pieces of an item (jewels) and 1,000,000 account coins, as the server allows ("Max. 1,000" under it), and the
currency button names the chosen currency like a drop-down ("Zen ▼"); client-only, legacy theme rcss in `client-data/`.

Version 1.51.3 (2026-12-04) is a fork-only release on upstream `v1.51.0`: in Chaos Castle the Rage Fighter holds two
Piercing Blade Gloves (+0) instead of the two Swords of Destruction the Dark Knight gets, which stuck out of its fist
poses as long blades.

Version 1.51.4 (2026-12-05) is a fork-only release on upstream `v1.51.0` with the pre-launch fixes: upstream picks for
the Rage Fighter's Beast Uppercut crash, the party members' HP bars, the skill list cleared in full, a frame whose
vertices didn't reach the GPU, the Jerint and Illusion Temple NPC dialog, the vault list and the drop preview; and the
character window shows the Elf Soldier buff as the server gives it (25 + level/18, up to level 180).

Version 1.51.5 (2026-12-05) is a fork-only release on upstream `v1.51.0`: Dragon Roar's tooltip and AG check use
Skill.bmd's 30 AG again, as the server charges since image mv29 (`dragon-roar-ag-30.sql`; mana stays 40), and the
fork's `Buffs/Buffs.json` takes the live Damage Reflection values (10 % + energy/4000, at most 40 %) that the zips
already shipped from `client-data`.

Version 1.51.6 (2026-12-07) is a fork-only release on upstream `v1.51.0`: PvP mode (`feat(pvp)`: `/pvp [on|off]` or
Ctrl+S, "PvP Mode" badge, party and guild safe) and the boss damage top 5 in the top-right corner (`feat(bosses)`, needs
mu-volta-plugins "boss damage ranking"; the dropping boss's loot goes to the player with the most damage and its party),
also the Damage Reflection buff values matching the server (`fix(reflect)`).

Version 1.51.7 (2026-12-07) is a fork-only release on upstream `v1.51.0`: the PvP mode ON message comes in two short
lines instead of one long line across the screen (`fix(pvp)`).

Version 1.51.8 (2026-12-07) is a fork-only release on upstream `v1.51.0`: Soul Barrier's rings no longer stay on the
next character or NPC that takes a slot (seen after switching game windows, `fix(effects)`); the mouse wheel zooms
again without F10 (`fix(camera)`, upstream's `PlayerZoom.json` started locked); a hit no longer cuts the Magic
Gladiator's Flame Strike and Gigantic Storm (`fix(effects)`).

Version 1.51.9 (2026-12-07) is a fork-only release on upstream `v1.51.0`: a VIP buff icon ("VIP / EXP +10%", buff
103, which was the unused Gladiator's Honor) with the VIP time left from the new packet C1 09 FA 05 (32-bit seconds),
and buff countdowns that count days (`feat(buffs)`); the Dark Horse adds one tile of skill range instead of two and
Chaotic Diseier shows 35 AG (`feat(pets)`, `feat(skills)`); Flame Strike reaches 4 tiles (`feat(skills)`); the Imp
and Guardian Angel tooltips say 15%.

Version 1.51.10 (2026-12-08) is a fork-only release on upstream `v1.51.0`: Chain Drive lunges next to its target
together with its swing (the hero starts the server's dash right away instead of punching the air until the move
arrives; a move during the swing slides at 0.45 instead of 0.2 per step, `fix(skills)`); Dark Side shows 35 mana and
its strengthener 42 (`feat(skills)`).

Version 1.51.11 (2026-12-08) is a fork-only release on upstream `v1.51.0`: Chain Drive dashes once, on the server's
move (the hero no longer dashes by itself at the cast: when its tile and the server's differed it slid twice and the
dash looked too fast and too far, `fix(skills)`).

Version 1.51.12 (2026-12-08) is a fork-only release on upstream `v1.51.0`: Chain Drive turns the fighter to its
target before the swing (with his back to it he swung and lunged backwards, `fix(skills)`); Penetration shows 3 AG,
its strengthener 5, Multi-Shot 5 (`feat(skills)`).

Version 1.51.13 (2026-12-08) is a fork-only release on upstream `v1.51.0`: a fully charged Nova is released at the
character under the cursor, so it can hit an aimed player (`feat(skills)`, with OpenMU mv40); the vault pin keypad
centres its digits (`fix(ui)`).

Version 1.51.14 (2026-12-09) is a fork-only release on upstream `v1.51.0`: Expansion of Wizardry's aura no longer
stays where another wizard teleported from (`fix(effects)`).

Version 1.51.15 (2026-12-09) is a fork-only release on upstream `v1.51.0`: the MU Helper casts the Summoner's
Explosion, Requiem and Pollution with the client in the background (`fix(helper)`).

Version 1.51.16 (2026-12-10) is a fork-only release on upstream `v1.51.0`: no exclusive fullscreen, so alt+tab no
longer blacks the screen (`fix(window)`).

Version 1.51.17 (2026-12-11) is a fork-only release on upstream `v1.51.0`: a refused right-click equip (a shield
next to a two-handed weapon) no longer loses the item and blocks the character (`fix(inventory)`); the character
window adds the Elf's Greater Damage and Greater Defense (`feat(character)`); the arrow count and pet health
frames move below the PvP Mode badge (`fix(hud)`).

Version 1.51.18 (2026-12-11) is a fork-only release on upstream `v1.51.0`: 1.51.17 (tagged, never published) plus
opening the expanded inventory no longer picks up an item (`fix(inventory)`).

Version 1.51.19 (2026-12-11) is a fork-only release on upstream `v1.51.0`: the MU Helper's PvP counterattack
confirms an attacker from a hit on the hero again (`fix(helper)`).

Version 1.51.20 (2026-12-14) is a fork-only release on upstream `v1.51.0`: the MU Helper windows fit their
English and Spanish texts (`fix(helper)`), boots show no "Moving speed" line (`fix(items)`), and an Elf's bow
approach to an out-of-range monster reaches the server (`fix(combat)`).

Version 1.51.21 (2026-12-14) is a fork-only release on upstream `v1.51.0`: D3D12 runs on GPUs without Resource
Binding Tier 2 or shader model 6 (`feat(render)`, low-spec laptops), the MU Helper detail tabs fit their captions
and the extension-function box is gone (`fix(helper)`), and the Elf's bow approach sends its walk once instead of
every frame (`fix(combat)`).

Version 1.51.22 (2026-12-14) is a fork-only release on upstream `v1.51.0`: the Elf's bow approach keeps its walk
while the target stays put, so the server no longer pulls her back (`fix(combat)`, 1.51.21's check wasn't enough).

Version 1.51.23 (2026-12-14) is a fork-only release on upstream `v1.51.0`: the shop shows the Zen prices of the
Blood Castle 1-4 and Devil Square 1-3 tickets Lumen the Barmaid sells (75k-750k and 100k-600k; NPCs pay a third,
rounded down to 100 like the server), matching mu-volta-client `server-sql/blood-castle-rework-1214.sql` (`fix(gameplay)`).

Version 1.51.24 (2026-12-15) is a fork-only release on upstream `v1.51.0`: the Events window (H) is shorter: the
countdowns, then each event's next two starts in local time, event names without "invasion", and a last line pointing
to the full schedule at muvolta.com/events (`feat(ui)`).

Version 1.51.25 (2026-12-16) is a fork-only release on upstream `v1.51.0`: the guild mark editor shows the colours the
finished mark gets (`fix(guild)` 31b84c550), the guild announcement wraps inside its box in all three themes (`fix(guild)`
0bc3b774e), and the Cursed Santa (476) is drawn at scale 2.5 for the Christmas event (bc055d98b). Its client data (in
mu-volta-client) also drops the "+20 damage" lines of the Christmas ring (13/41) tooltip, matching the server.

Version 1.51.26 (2026-12-17) is a fork-only release on upstream `v1.51.0`: Blood Castle's drawbridge comes down also when
it is off camera at the moment the server lowers it (`fix(bloodcastle)` 6063ade2d; it stayed raised for the rest of the
event for that player), and the Christmas Tree NPC 700 draws Santa Village's tree (Object63/Object11.bmd) for the
Christmas event in Devias (`feat(monsters)` 7b1304746, 09e0a3ba6).

Version 1.51.27 (2026-12-17) is a fork-only release on upstream `v1.51.0`: buff 91 (the Blessing of Christmas, unused on
our server) becomes the Christmas EXP buff, "Christmas Event / EXP +10%" with the time left from packet FA 05, which
the server gives every character while the Christmas experience bonus runs; its old attack and defense bonus and chat
message are gone (`feat(buffs)` 267716c5a).

Version 1.51.31 (2026-12-22) is a fork-only release on upstream `v1.51.0`: the global market (`feat(market)`, Y from anywhere, Julia NPC 547 at the clerk; needs OpenMU image mv49 or later), the event window's invasion bosses left and 'killed by' lines (`feat(events)`), the MU Helper aims self buffs at the hero instead of the cursor, so a DK with Swell Life no longer walks off (`179718182`), potions from the Magic Backpack once the main grid has none (`a35e396c3`) and long chat lines split at the width they are drawn (`38eddbdb6`).

Version 1.51.34 (2026-12-24) is a fork-only release on upstream `v1.51.0`: fixes the memory leak of 1.51.32 and 1.51.33. The renderer gave frame fences back to SDL before SDL had reclaimed their frames, so buffers stayed in use and each later frame got new 64 MB copies: several GB within minutes on slow PCs (a client froze or failed to load textures), 8-16 GB after hours on fast ones. A fence now goes back only after the next presenting submit (`1683dc014`). Checked: two clients in busy maps on live stayed at 1.8 GB, where 1.51.33 clients of the same age were at 4-5 GB.

Version 1.51.42 (2026-12-31) is a fork-only release on upstream `v1.51.0`: 1.51.41, which was never given to players, plus the command window's Guild button on the assistant master (`feat(guild)`, needs OpenMU image mv67). Publish it together with the server release, like 1.51.41.

Version 1.51.41 (2026-12-31) is a fork-only release on upstream `v1.51.0`: the Weekend Pack of the in-game shop (item 14/180, VIP and both seals for 3 days). Its shop script needs the server's cash-shop-goblin-store.sql and plugins DLL of the same release, so publish them together. Needs the client-data of the same release.

Version 1.51.40 (2026-12-30) is a fork-only release on upstream `v1.51.0`, for the server release mv64 with goblin-seals-1230.sql. The Goblin Point shop's seals last 3 hours and cost less, with new 1-day seals (items 14/178 and 14/179); its shop script and the server's prices have to match, so publish both together. The MU Helper's plain attacks keep the attack speed (no more speed hack warnings with Basic Attack Fallback), a combo short of mana or AG falls back to plain attacks, and the item list refuses names that could not be saved. LostTower8 is listed after LostTower7, the market's item column is wider, and a whisper to an offline or unknown character says so (the server's new C1 0C answer 2). Needs the client-data of the same release.

Version 1.51.39 (2026-12-28) is a fork-only release on upstream `v1.51.0`: typed text shows again in the prompts' field after a password prompt (store price, trade and vault zen), and Kalima's water reaches the edges of wide or zoomed-out windows. Client only.

Version 1.51.38 is a fork-only release on upstream `v1.51.0`, for the server release mv61 with infinity-arrow-level-1-1228.sql. It replaces 1.51.37, which was built but never published, and has all of it. Infinity Arrow needs level 1 instead of 100 (`16533870e`). With an older client the skill stays red below level 100.

Version 1.51.37 is a fork-only release on upstream `v1.51.0`, for the server release mv61 (`market-wcoin-on.sql`): items can be sold for W Coin in the global market (sell menus, search filter, own tax; `53d9d079c`), and the market's Collect tab lists each sale with its buyer and what is left to collect, and each waiting item (`a7ea96dca`). On an older server W Coin isn't offered and the Collect tab shows no sales. Needs the client-data of the same release (`global_market.rml` and its two themes).

Version 1.51.36 (2026-12-27) is a fork-only release on upstream `v1.51.0`, with the server release of the same day (mv60, infinity-arrow-no-mana-1227.sql): Infinity Arrow and its Strengthener cost no mana, only AG (`0b1077a47`). With an older client the tooltip still says 50 mana, and it refuses the cast below that.

Version 1.51.35 (2026-12-25) is a fork-only release on upstream `v1.51.0`, with the server release of the same day (mv57, infinity-arrow-elves-1225.sql, fireburst-scroll-level-60-1225.sql): Infinity Arrow needs level 100 instead of 220 (`3e562d2d1`), and Fire Burst and the Scroll of FireBurst need level 60 instead of 74, the energy staying 79 (`65d911024`, client-data `b588428`).

Version 1.51.33 (2026-12-23) is a fork-only release on upstream `v1.51.0`: a client left minimized or AFK no longer freezes when you come back. The guild-mark upload queue kept growing while frames were skipped (GB in half an hour) and the first frame drawn on return took minutes to drain it; it now keeps one upload per texture (`7f4aac51f`). On macOS, a window the system doesn't show (display asleep, screen locked) no longer waits 1 s per frame for a swapchain texture: it pauses asking for 5 s and runs at 25 fps (`ddc1462ff`). Checked: 3 clients minimized 51 min on live stayed at 1.5-1.9 GB and answered at once (1.51.32 clients reached 4.3-6.4 GB and froze).

Version 1.51.32 (2026-12-23) is a fork-only release on upstream `v1.51.0`: the W Coin buffs of calendar days (seals, Cherry Blossom Wine, EXP pack, items 14/172-177, used with a right-click; `e445c8e77`) and the VIP buff saying EXP +20% (`1b2232986`), both for OpenMU image mv55 and the shop SQL of 2026-12-23; the renderer waits at most 100 ms for a free swapchain texture, so a minimized or covered window no longer freezes the game (`02f79cbe7`); the trade request question closes when the server answers or times out the request (`c3797d066`); Follow and the MU Helper no longer run together and follow walks are only re-sent when needed (`76c29201c`, `81b658d32`).

Version 1.51.30 (2026-12-19) is a fork-only release on upstream `v1.51.0`: the automatic reconnect gives up after
three "account is already connected" answers in a row and goes back to the login screen with that message, instead of
logging in again every ~15 s and fighting another computer over the account (`483e760a2`); the Orb of Summoning shows
the energy the server checks when learning (90/170/190/230/250/260/280, was 30/60/90/130/170/210/300; `f0d92cf59`).

Version 1.51.29 (2026-12-18, launch night) is a fork-only release on upstream `v1.51.0`: the Rage Fighter button in
character creation is grayed out until the server unlocks the class (card flag 0x08, OpenMU sends it from the account's
unlocked classes; MU Volta unlocks RF at level 180). Before, the client only read the MG, DL and Summoner flags.

Version 1.51.28 (2026-12-17) is a fork-only release on upstream `v1.51.0`: the login serial carries the client build,
`MUVOLTA-00000001` (build 1; older clients sent `k1Pk2jcET48mxL3b`, build 0). The server's client build check
(mu-volta-plugins, live since 2026-12-17 with MinimumBuild 0) can then refuse older builds with login result 6, "New
version of game is required" (`feat(network)` c021a3d0f). Raise the number only in a release the server should require.

The teleport/PvP follow-up requires the matching OpenMU gameplay core and MU Volta plugin,
with `CooldownMilliseconds = 2000` on the server. Client readiness uses the server's landing
packet, not a timer started at the click; ordinary warps, map changes and revival reset it.
Rebuild and replace the local runtime and the three themes' `main_frame.rcss` together.

Teleport requests are gated while awaiting server confirmation (a missing response expires
after two seconds). Rejected requests use a landing-shaped position packet in OpenMU 0.10.1:
only a preceding confirmed skill animation may produce the landing effect or start recovery.
Duplicate confirmations do not replay takeoff effects. Teleport is excluded from automatic
attack persistence, while holding the cast button still repeats once the skill is ready.
Confirmed landing animations are not immediately overwritten with the standing action.
For observers, a still-present, living character stranded in teleport fade-out for five
seconds fades back in without replaying effects. Normal scope recreation resets this
watchdog; repeated takeoff packets do not extend it. It does not reveal cloaked players,
resurrect removed characters, alter the local hero's cooldown, or repair a missing server
scope/spawn notification.

Every outgoing area cast revalidates its extra target using the normal attack rules,
even when it came from a saved movement/autoattack target. Without Ctrl a neutral player
is sent as no explicit target (`0xFFFF`). Ctrl is also required against outlaw or rival-guild
targets in ordinary PvP, regardless of either player's karma. Duels and designated PvP events
retain their normal exceptions; monster targets are unchanged.

Deploy with the strict-aimed MU Volta area-PvP plugin: it no longer allows unaimed ordinary
AoE hits just because self-defense or rival guilds are active. Without that server update,
omitting the target alone does not prevent automatic area hits. Ordinary PvP affects only
the Ctrl-aimed opponent, even during an existing fight; party, safe-zone and event protections
remain enforced. Keyboard state itself is not transmitted; this uses the existing target field.

The gameplay balance release includes event ingredients/tickets (BC, DS and Illusion Temple) showing
the server's 5,000 Zen per level selling price (+0 also 5,000); NPC buying prices are three
times that. Chat input accepts at most 60 Unicode characters (up to 240 UTF-8 bytes, within
the one-byte packet length), including pasted text; whisper recipients are limited to 10.
History insertion is clamped without cutting a UTF-8 character. Limits survive theme reloads.
Deploy with the matching MU Volta server balance update; copy `chat_input.rml` into
`mu-volta-client/client-data/Interface/RmlUi/` because release runtimes contain no game data.

```sh
git tag muvolta-v1.45.0 && git push --force-with-lease fork muvolta muvolta-v1.45.0
```

The `MU Volta Release` workflow builds the Windows runtime and attaches it to the
`muvolta-v1.45.0` release. Each push to `muvolta` also runs the build (and its tests) without releasing, to fill
the caches: tags can read only the default branch's caches, not each other's. With warm caches (vcpkg packages,
dependency sources, ccache) a tag's build takes about 10-15 minutes; a cold one, e.g. after a runner image brings
a new cl.exe, about 50. Build the macOS runtime locally and upload it to the same release with
`gh release upload muvolta-v1.45.0 MuMain-macos-native-arm64-release-editor-off-no-data.tar.gz --repo nahuedomino/MuMain`.
The game data still comes from the upstream release.

To ship new patches for the same upstream version, release a fork-only patch version (e.g. `v1.36.1`
on top of upstream `v1.36.0`). Create the release with notes that name the upstream base, because the
workflow's default notes assume the tag is an upstream version and the client packaging reads the base
from them:

```sh
git tag muvolta-v1.36.1 && git push origin muvolta muvolta-v1.36.1
gh release create muvolta-v1.36.1 --verify-tag --title "MU Volta v1.36.1" \
  --notes "Upstream v1.36.0 with the MU Volta patches of the muvolta branch. Game data: the upstream release v1.36.0."
```

When syncing with a new upstream release, rebase from the upstream tag (not the patch version).

## Sync with a new upstream release

```sh
git fetch --no-recurse-submodules origin --tags
git switch muvolta
git branch muvolta-pre-1.51.0
git rebase --onto v1.51.0 v1.50.0      # replay our patches on the new tag
```

Drop a patch when upstream ships its own fix. Compare the `build-windows` job of
`.github/workflows/ci.yml` with `muvolta-release.yml` and copy any changes. Then tag
`muvolta-v1.51.0` and push with `--force-with-lease` for the rebased branch.
