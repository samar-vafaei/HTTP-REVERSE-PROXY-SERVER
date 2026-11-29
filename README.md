make all        compile the project

make run        compile and run the project

make clean      remove the executable file




htop
dmesg -w
./test_request.sh
curl --output - http://localhost:80/.svn/collect_logs
watch -n 1 "ss -tanp | awk 'NR==1 || /proxy-server/ {print \$1, \$4, \$5}'"

