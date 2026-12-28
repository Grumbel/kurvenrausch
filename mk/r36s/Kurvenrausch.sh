#!/bin/bash
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Kurvenrausch: PortMaster launcher for the R36S / ArkOS (and alike).

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi
source "$controlfolder/control.txt"
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR="/$directory/ports/kurvenrausch"
cd "$GAMEDIR" || exit 1
> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1

# Lap times and choices stay with the port (not under ~/.local — SD card only).
mkdir -p "$GAMEDIR/conf"
export XDG_STATE_HOME="$GAMEDIR/conf"
export KURVENRAUSCH_STATE_DIR="$GAMEDIR/conf"
# The pad's layout from PortMaster, for SDL's game controller API.
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
# SDL3 KMS/DRM on ArkOS/dArkOS: libEGL.so.1 is not the Mali driver. Point at
# the bifrost stack so the OpenGL context can load EGL/GLES.
if [ -z "${SDL_EGL_LIBRARY:-}" ] && [ -e /usr/lib/aarch64-linux-gnu/libMali.so ]; then
  export SDL_EGL_LIBRARY=/usr/lib/aarch64-linux-gnu/libMali.so
  export SDL_VIDEO_EGL_DRIVER="${SDL_VIDEO_EGL_DRIVER:-$SDL_EGL_LIBRARY}"
  export SDL_VIDEO_GL_DRIVER="${SDL_VIDEO_GL_DRIVER:-$SDL_EGL_LIBRARY}"
fi

# gptokeyb: Select+Start quits.
$GPTOKEYB "kurvenrausch" &
pm_platform_helper "$GAMEDIR/kurvenrausch"
# SDL3 comes with the port (ArkOS does not ship it).
export LD_LIBRARY_PATH="$GAMEDIR/libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
./kurvenrausch --fullscreen
pm_finish
