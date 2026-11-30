# /etc/profile.d/10-titan.sh
# shellcheck shell=bash
# Titan Linux 1.8 - entorno de shell de la ISO en vivo.
#
# Define el prompt, los alias comodos y el mensaje de bienvenida. Lo carga
# bash en cada shell de login (que es lo que arranca getty con autologin).

# No ensuciar la salida de scripts no interactivos.
case $- in
  *i*) ;;
  *) return ;;
esac

# --- version de la distribucion, leida una sola vez -----------------------
if [[ -z "${TITAN_PRETTY_NAME:-}" ]]; then
  if [[ -r /etc/titan-release ]]; then
    TITAN_PRETTY_NAME="$(sed -n 's/^PRETTY_NAME="\(.*\)"$/\1/p' /etc/titan-release)"
  fi
  TITAN_PRETTY_NAME="${TITAN_PRETTY_NAME:-Titan Linux}"
  export TITAN_PRETTY_NAME
fi

# --- ¿esta shell es la que ve el usuario? ---------------------------------
# En tty1, /etc/profile.d/20-titan-scrollback.sh sustituye esta shell por una
# sesion de tmux, y la shell de dentro vuelve a leer ESTE MISMO fichero. Si las
# dos imprimieran el banner, se veria dos veces seguidas (que es lo que pasaba):
# una de la shell que va a morir y otra de la de dentro de tmux. Asi que la
# shell que va a ser sustituida no imprime nada y lo pone la de dentro, que es
# la que se ve de verdad.
#
# La condicion es la misma que la del envoltorio, a proposito: si no se va a
# sustituir (no hay tmux, o ya estamos dentro, o no es tty1), esta shell ES la
# visible y toca imprimir.
TITAN_SHELL_VISIBLE=1
if [ -z "${TMUX:-}" ] && [ "$(tty 2>/dev/null)" = "/dev/tty1" ] \
   && command -v tmux >/dev/null 2>&1; then
  TITAN_SHELL_VISIBLE=0
fi
export TITAN_SHELL_VISIBLE

# --- banner ---------------------------------------------------------------
_titan_banner() {
  local cyan=$'\033[38;2;56;214;255m' blue=$'\033[38;2;79;196;255m'
  local violet=$'\033[38;2;146;150;255m' dim=$'\033[38;2;120;132;150m'
  local reset=$'\033[0m' bold=$'\033[1m'
  cat <<BANNER
${cyan}█████${reset} ${blue}█████${reset} ${cyan}█████${reset} ${violet} ██   ${reset} ${blue}█   █${reset}
${cyan}  ██${reset}   ${blue}  ██${reset}   ${cyan}  ██${reset}  ${violet}█████${reset}  ${blue}██  █${reset}
${cyan}  ██${reset}   ${blue}  ██${reset}   ${cyan}  ██${reset}  ${violet}█████${reset}  ${blue}█ █ █${reset}
${cyan}  ██${reset}   ${blue}  ██${reset}   ${cyan}  ██${reset}  ${violet}██ ██${reset}  ${blue}█  ██${reset}
${cyan}█████${reset}   ${blue}█████${reset}   ${cyan}█████${reset}  ${violet}█   █${reset}  ${blue}█   █${reset}
${dim}      L I N U X${reset}
${bold}${TITAN_PRETTY_NAME}${reset}
${dim}$(uname -sr)$( [ -d /run/archiso ] && printf "  |  en vivo: cambios descartados al apagar")${reset}

BANNER
}

# --- prompt ---------------------------------------------------------------
# user@host:cwd $
PS1='\[\033[38;2;56;214;255m\]\u\[\033[38;2;120;132;150m\]@\[\033[38;2;79;196;255m\]\h\[\033[0m\]:\[\033[38;2;146;150;255m\]\w\[\033[0m\]\$ '
PS2='> '

# --- prompt de la terminal del escritorio (diseño «Inti», 2026-11-29) ------
# En kitty y foot, en dos líneas:
#   ~/Proyectos/web  ⎇ main  ✗ 127      carpeta en dorado, rama de git, error
#   ❯                                   verde, o rojo si la orden falló
# con una línea en blanco entre orden y orden. La consola de texto (tty)
# sigue con el prompt de arriba: su letra no tiene ❯ ni ⎇.
# La rama se lee de .git/HEAD sin arrancar git (no frena el prompt).
_titan_rama() {
  local d="$PWD" cabeza
  while [ -n "$d" ]; do
    if [ -f "$d/.git/HEAD" ]; then
      read -r cabeza < "$d/.git/HEAD"
      case "$cabeza" in
        ref:\ refs/heads/*) printf '%s' "${cabeza#ref: refs/heads/}" ;;
        *) printf '%s' "${cabeza:0:7}" ;;
      esac
      return
    fi
    [ "$d" = / ] && return
    d="${d%/*}"; [ -z "$d" ] && d=/
  done
}

_titan_prompt() {
  local codigo=$? rama linea
  local oro='\[\033[1;38;2;246;173;59m\]' mor='\[\033[38;2;198;120;221m\]'
  local rojo='\[\033[1;38;2;255;95;87m\]' verde='\[\033[1;38;2;40;200;64m\]' fin='\[\033[0m\]'
  # Título de la ventana o pestaña: la carpeta actual
  printf '\033]0;%s\007' "${PWD##*/}"
  linea="${oro}\w${fin}"
  rama="$(_titan_rama)"
  [ -n "$rama" ] && linea="${linea}  ${mor}⎇ ${rama}${fin}"
  [ "$codigo" -ne 0 ] && linea="${linea}  ${rojo}✗ ${codigo}${fin}"
  if [ "$codigo" -ne 0 ]; then linea="${linea}\n${rojo}❯${fin} "; else linea="${linea}\n${verde}❯${fin} "; fi
  # Respiro entre orden y orden (no antes del primer prompt)
  if [ -n "${_TITAN_PROMPT_PRIMERO:-}" ]; then
    PS1="\n${linea}"
  else
    _TITAN_PROMPT_PRIMERO=1
    PS1="${linea}"
  fi
}

case "${TERM:-}" in
  xterm-kitty|foot|foot-*)
    # El prompt va primero (necesita el código de la orden) y se quita la
    # orden de título de /etc/bash.bashrc de Arch, que lo pisaría con
    # usuario@equipo:carpeta. El resto de órdenes se respetan.
    _tpc=(_titan_prompt)
    for _c in "${PROMPT_COMMAND[@]}"; do
      case "$_c" in
        *'\033]0;'*|_titan_prompt*) ;;
        *) [ -n "$_c" ] && _tpc+=("$_c") ;;
      esac
    done
    PROMPT_COMMAND=("${_tpc[@]}")
    unset _tpc _c
    PS2='\[\033[38;2;120;132;150m\]… \[\033[0m\]'
    ;;
esac

# --- alias comodos -------------------------------------------------------
alias ll='ls -alhF --color=auto'
alias la='ls -A --color=auto'
alias l='ls -CF --color=auto'
alias ..='cd ..'
alias ...='cd ../..'
alias grep='grep --color=auto'
alias diff='diff --color=auto'
alias df='df -h'
alias du='du -h'
alias free='free -h'
alias lsblk='lsblk -f'
alias ping='ping -c 5'
alias please='sudo'

# --- orden no encontrada: decir qué paquete la trae -----------------------
# Busca en la lista de paquetes de pkgfile, guardada en el equipo (la
# actualiza pkgfile-update.timer desde los mismos espejos que pacman): no se
# envía a ningún sitio lo que se escribe.
command_not_found_handle() {
  local orden="$1" paquetes=""
  local gris=$'\033[38;2;150;156;170m' oro=$'\033[38;2;246;173;59m' fin=$'\033[0m'
  if command -v pkgfile >/dev/null 2>&1; then
    paquetes="$(pkgfile -b -- "$orden" 2>/dev/null)"
  fi
  if [ -n "$paquetes" ]; then
    local n primero
    n="$(printf '%s\n' "$paquetes" | wc -l)"
    primero="$(printf '%s\n' "$paquetes" | head -n1)"
    printf '«%s» no está instalado.\n' "$orden" >&2
    if [ "$n" -eq 1 ]; then
      printf 'Lo trae el paquete %s%s%s. Para instalarlo:\n' "$oro" "${primero#*/}" "$fin" >&2
    else
      printf 'Lo traen estos paquetes:\n' >&2
      printf '%s\n' "$paquetes" | sed "s|^[^/]*/|    |" >&2
      printf 'Para instalar el primero:\n' >&2
    fi
    printf '    %ssudo pacman -S %s%s\n' "$oro" "${primero#*/}" "$fin" >&2
    printf '%so búscalo en la Tienda.%s\n' "$gris" "$fin" >&2
  else
    printf 'No existe la orden «%s». Revisa que esté bien escrita.\n' "$orden" >&2
  fi
  return 127
}

# --- terminal del escritorio: solo la versión de la terminal ----------------
# En kitty o foot no se pinta la bienvenida de la consola: se dice qué
# terminal es y su versión, en gris. La versión se guarda en ~/.cache para no
# arrancar el programa cada vez (se renueva cuando se actualiza).
_titan_version_terminal() {
  local prog="$1" ruta cache version=""
  ruta="$(command -v "$prog" 2>/dev/null)" || return 0
  cache="${XDG_CACHE_HOME:-$HOME/.cache}/titan/version-$prog"
  if [ -s "$cache" ] && [ "$cache" -nt "$ruta" ]; then
    cat "$cache"
    return 0
  fi
  case "$prog" in
    kitty) version="$(kitty --version 2>/dev/null | awk '{print $1" "$2}')" ;;
    foot)  version="$(foot --version 2>/dev/null | sed -n 's/^foot version: \([^ ]*\).*/foot \1/p')" ;;
  esac
  [ -n "$version" ] || return 0
  mkdir -p "${cache%/*}" 2>/dev/null && printf '%s\n' "$version" > "$cache" 2>/dev/null
  printf '%s\n' "$version"
}

case "${TERM:-}" in
  xterm-kitty) TITAN_TERMINAL_GRAFICA=kitty ;;
  foot|foot-*) TITAN_TERMINAL_GRAFICA=foot ;;
  *)           TITAN_TERMINAL_GRAFICA= ;;
esac

if [ -n "$TITAN_TERMINAL_GRAFICA" ]; then
  if [ -z "${TITAN_VERSION_IMPRESA:-}" ]; then
    # Marca SIN exportar: evita la doble carga (perfil + .bashrc) en la misma
    # shell, pero cada pestaña o ventana nueva vuelve a decirlo.
    TITAN_VERSION_IMPRESA=1
    _titan_v="$(_titan_version_terminal "$TITAN_TERMINAL_GRAFICA")"
    [ -n "$_titan_v" ] && printf '\033[38;2;120;132;150m%s\033[0m\n' "$_titan_v"
    unset _titan_v
  fi
elif [ "$TITAN_SHELL_VISIBLE" = 1 ] && [ -z "${TITAN_BANNER_IMPRESO:-}" ]; then
  # /etc/profile carga este fichero y despues ~/.bashrc lo vuelve a cargar en
  # la misma shell (para las shells que no son de login). Sin esta marca la
  # bienvenida sale dos veces seguidas. La marca se exporta para que tambien
  # la vean las shells hijas de la sesion.
  TITAN_BANNER_IMPRESO=1
  export TITAN_BANNER_IMPRESO
  _titan_banner

  # --- pista de que se puede consultar -----------------------------------
  # Las dos ultimas lineas no son decorativas. La consola de texto del kernel no
  # puede hacer scroll (la del live la dibuja fbcon, que no tiene historial; ver
  # /etc/tmux.conf), asi que la shell de tty1 corre dentro de una sesion de tmux:
  # con RePag se vuelve a leer lo que se salio de la pantalla, y con q o Esc se
  # vuelve al final, que es la ultima linea, la de abajo. La rueda del raton
  # tambien vale, y con Shift+RePag NO: el kernel se come esa tecla (por eso
  # aqui pone RePag y no Shift+RePag).
  cat <<'HINT'
    titan            resumen del sistema (fastfetch con logo de Titan)
    titan info       datos clave en formato clave=valor
    titan doctor     comprobacion de la instalacion
    titan commands   el catalogo de comandos basicos de Linux
    man <comando>    documentacion
    RePag o rueda    historial de la salida (q o Esc vuelve al final)
    Ctrl+b d         desprender la sesion sin cerrarla
HINT
fi
