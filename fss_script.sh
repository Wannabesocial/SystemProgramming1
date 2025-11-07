#/bin/bash

#Check if user give us 2 input arguments
if [ "$#" != 2 ]; then 
    echo "./fss_script <path> <command>"
    exit 1
fi

#Check if command is valid
if [ "$2" != "listAll" ] && [ "$2" != "listMonitored" ] && [ "$2" != "listStopped" ] && [ "$2" != "purge" ]; then
    echo "No such command"
    echo "Valid commands: listAll, listMonitored, listStopped, purge"
    exit 1
fi

#Check if you give command in path
if [ "$1" = "listAll" ] || [ "$1" = "listMonitored" ] || [ "$1" = "listStopped" ] || [ "$1" = "purge" ]; then
    echo "You give command in path potition"
    exit 1
fi

#Check that path is a existed file/directory
if [ ! -f "$1" ] && [ ! -d "$1" ]; then
    echo "The given file/directory does not exist"
    exit 1
fi

#You give a file commantd but not a file path
if [ "$2" != "purge" ] && [ ! -f "$1" ]; then
    echo "You give a file command with a invalid file path"
    exit 1
fi

#We purge
if [ "$2" = "purge" ]; then
    echo "Deleting $1..."

    if [ -f "$1" ]; then
        rm "$1" #Is file
    else
        rm -r "$1" #Is directory
    fi

    echo "Purge complete"
    exit 0
fi 

declare -a history

#We read the file and we save only the important things (time(0,1), source, target, operation, result(5))
while IFS= read -r line; do
    i=0
    string=""
    for word in $line; do
        case $i in
            0) 
                clean="${word:1}"
                string+="$clean"
                ;;
            1) 
                clean="${word:0:-1}"
                string+=" $clean"
                ;;
            2) 
                clean="${word:1:-1}"
                string+=" $clean"
                ;;
            3) 
                clean="${word:1:-1}"
                string+=" $clean"
                ;;
            5)
                clean="${word:1:-1}"
                string+=" $clean"
                ;;
            6)
                clean="${word:1:-1}"
                string+=" $clean"
                ;;
        esac

        ((i++))
    done

    history+=("$string")
done < "$1"

#We have dictionaries and the key is the (source directory)
declare -A last_All #last appearance for every directory for all operation exept CANCEL
declare -A last #last appearance for every directory not matter the operation

#Save only the last appearance for every directory
for i in "${history[@]}"; do
    read -ra h_word <<< "$i" #Now we have a array of strings

    #If exist update it, if not add it
    last["${h_word[2]}"]="${h_word[0]} ${h_word[1]} ${h_word[2]} ${h_word[3]} ${h_word[4]} ${h_word[5]}"
    
    #If opetation not CANCEL add it 
    if [ "${h_word[4]}" != "CANCEL" ]; then
        last_All["${h_word[2]}"]="${h_word[0]} ${h_word[1]} ${h_word[2]} ${h_word[3]} ${h_word[4]} ${h_word[5]}"
    fi
done


if [ "$2" = "listAll" ]; then
    for i in "${last_All[@]}"; do
        read -ra word <<< "$i"

        echo "${word[2]} -> ${word[3]} [Last Sync: ${word[0]} ${word[1]}] [${word[5]}]"
    done

else
    for i in "${last[@]}"; do

        read -ra word <<< "$i"

        if [ "$2" = "listMonitored" ] && [ "${word[4]}" != "CANCEL" ]; then

            echo "${word[2]} -> ${word[3]} [Last Sync: ${word[0]} ${word[1]}]"

        elif [ "$2" = "listStopped" ] && [ "${word[4]}" = "CANCEL" ]; then

            echo "${word[2]} -> ${word[3]} [Last Sync: ${word[0]} ${word[1]}]"
        fi
    done
fi

exit 0
