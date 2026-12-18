#!/bin/bash
# todo - tiny to-do list in pure Bash (4+). Help: todo man
set -f                       # never expand * or ? from arguments into file names
f=${TODO_FILE:-$HOME/.todo}
R= G= Y= B= M= C= H= D= N=
[[ -t 1 && -z $NO_COLOR ]] && R=$'\e[31m' G=$'\e[32m' Y=$'\e[33m' B=$'\e[34m' \
  M=$'\e[35m' C=$'\e[36m' H=$'\e[1m' D=$'\e[2m' N=$'\e[0m'

die() { printf '%s\n' "$R$*$N" >&2; exit 1; }

load() {
  t=()
  [[ -e $f ]] || return 0
  [[ -f $f && -r $f ]] || die "Cannot read $f"
  mapfile -t t < "$f"
}

save() {
  { ((!${#t[@]})) || printf '%s\n' "${t[@]}"; } > "$f" || die "Cannot save $f"
}

# mark the array indexes named by args like: 2 4,6 8-10
pick() {
  local a p x y n IFS=$', \t\n'
  sel=()
  for a; do
    for p in $a; do
      [[ $p =~ ^([1-9][0-9]{0,8})(-([1-9][0-9]{0,8}))?$ ]] || die "Invalid task number: $p"
      x=${BASH_REMATCH[1]} y=${BASH_REMATCH[3]:-$x}
      ((x <= y && y <= ${#t[@]})) || die "Invalid task number: $p"
      for ((n = x; n <= y; n++)); do sel[n - 1]=1; done
    done
  done
  ((${#sel[@]})) || die "Give at least one task number"
}

list() {
  ((${#t[@]})) || { printf '%s\n' "${Y}No tasks. Add one: ${C}todo add <task>$N"; return; }
  local i=0 n=0 line num out="$H$M TO-DO $N"$'\n'
  for line in "${t[@]}"; do
    printf -v num '%3d' $((++i))
    if [[ $line == 1* ]]; then
      out+="$C$num $G[x] $D${line:2}$N"$'\n'
      ((n++))
    else
      out+="$C$num $Y[ ] $N$H${line:2}$N"$'\n'
    fi
  done
  printf '%s\n' "$out$G$n done$N | $Y$((i - n)) left$N"   # one write
}

add() {
  local all="$*" s added=()           # join the words first, with spaces
  local IFS=$',\r\n'                  # then split on commas and newlines
  for s in $all; do
    s=${s#"${s%%[![:space:]]*}"}   # trim left
    s=${s%"${s##*[![:space:]]}"}   # trim right
    [[ $s ]] && added+=("$s")
  done
  ((${#added[@]})) || die "Task cannot be empty"
  printf '0|%s\n' "${added[@]}" >> "$f" || die "Cannot save $f"
  printf "$G+ Added:$N %s\n" "${added[@]}"
}

toggle() {
  load; pick "$@"
  local i out=
  for i in "${!sel[@]}"; do
    if [[ ${t[i]} == 1* ]]; then
      t[i]="0|${t[i]:2}"; out+="$Y[ ] Reopened:$N ${t[i]:2}"$'\n'
    else
      t[i]="1|${t[i]:2}"; out+="$G[x] Done:$N ${t[i]:2}"$'\n'
    fi
  done
  save
  printf '%s' "$out"
}

remove() {
  load; pick "$@"
  local i out=
  for i in "${!sel[@]}"; do
    out+="$R- Deleted:$N ${t[i]:2}"$'\n'
    unset 't[i]'
  done
  save
  printf '%s' "$out"
}

usage() {
  printf '%s\n' "$H${M}usage:$N todo <command>" \
    "  ${B}ls$N                      list tasks (default)" \
    "  ${G}add$N <task>[, ...]       add tasks" \
    "  ${Y}do$N  <n>...              check or uncheck (2, 1,3 or 4-6)" \
    "  ${R}rm$N  <n>...              delete" \
    "  ${C}man$N                     full manual"
}

manual() {
  printf '%s\n' \
    "$H${M}TODO MANUAL$N" \
    "" \
    "${H}COMMANDS$N" \
    "  ${B}todo$N or ${B}todo ls$N          list tasks with their numbers" \
    "  ${G}todo add$N <task>[, ...]   add tasks; a comma starts a new one" \
    "  ${Y}todo do$N <n>...           check or uncheck tasks" \
    "  ${R}todo rm$N <n>...           delete tasks (no undo)" \
    "  ${C}todo man$N                 this manual" \
    "" \
    "${H}TASK NUMBERS$N" \
    "  One (2), several (1 3 or 1,3) or a range (4-6)." \
    "  If any number is wrong, nothing changes." \
    "  Numbers shift after deleting, so list again first." \
    "" \
    "${H}EXAMPLES$N" \
    "  todo add buy milk, call mom" \
    "  todo add \"don't forget (urgent)\"" \
    "  todo do 1 3" \
    "  todo rm 2 4-6" \
    "" \
    "${H}QUOTING$N" \
    "  Quote text with ' ( ) & ; | < > # or * in it." \
    "" \
    "${H}FILES AND SETTINGS$N" \
    "  Tasks are saved in ~/.todo, one per line: 0|open, 1|done." \
    "  If you edit it by hand, end the last line with a newline." \
    "  TODO_FILE=path  use another file" \
    "  NO_COLOR=1      turn colors off"
}

case ${1-ls} in
  ls)             load; list ;;
  add)            shift; add "$@" ;;
  do)             shift; toggle "$@" ;;
  rm)             shift; remove "$@" ;;
  man)            manual ;;
  *)              usage >&2; exit 1 ;;
esac
