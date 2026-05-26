#!/bin/bash

SER_DAILY="$(date +%F).txt"

FILE_PATH="/home/zedbee/service/$SER_DAILY"

mkdir -p /home/zedbee/service

service=(iaq.service)

for srv in "${service[@]}"; do
     if sudo systemctl restart "$srv"; then
        echo "$srv restarted successfully at $(date)" >> "$FILE_PATH"
     else
         echo "failed to restarted at $(date)" >> "$FILE_PATH"
     fi
done
