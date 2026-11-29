
#seq 1 1000 | xargs -P 100 -I {} \
#    curl -s http://localhost:80


#!/bin/bash

# for i in {1..10}; do
#     echo "Sending request $i"
#     curl -s http://localhost:80/.svn/collect_logs &
#     #curl -s http://localhost:8080/ &
# done

# wait

# echo "All 20 requests completed."

for i in {1..10}; do
    echo "Sending request $i"
    python3 client-1.py
done


