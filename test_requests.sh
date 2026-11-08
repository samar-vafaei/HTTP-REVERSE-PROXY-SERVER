
#seq 1 1000 | xargs -P 100 -I {} \
#    curl -s http://localhost:80


#!/bin/bash

for i in {1..20}; do
    echo "Sending request $i"
    curl -s http://localhost:80 &
done

wait

echo "All 20 requests completed."


