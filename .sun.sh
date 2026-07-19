#!/bin/bash

GOLD='\033[38;5;220m'
RESET='\033[0m'



COUNT=${1:-1}

read -r -d '' SUN_ART << 'EOF'
          :
      ;   :   ;
   .   \_,!,_/   ,
    `.,'     `.,'
     /         \
~ -- :         : -- ~
     \         /
    ,'`._   _.'`.
   '   / `!` \   `
      ;   :   ; 
          :

EOF

for ((i=1; i<=COUNT; i++)); do
    echo -e "${GOLD}${SUN_ART}${RESET}"
    echo "\n"    
    echo -e "${GOLD}Space echoes like an immense tomb, yet the stars still burn.\nWhy does the sun take so long to die ?${RESET}"
    
    if (( i < COUNT )); then
        echo ""
    fi
done
