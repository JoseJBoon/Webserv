#!/bin/bash

CGI=./bin/tests/cgi_test

#tests/cgi-bin/cgi_direct_response.sh
REQUEST=$(cat <<- 'EOF' | tr -d '\n'
	GET /cgi-bin/cgi_direct_response.sh HTTP/1.1\r\n
	Host: local/test\r\n
	\r\n
EOF
)

make cgi_test
printf "$REQUEST" | $CGI

echo 'EXIT CODE:' $?
