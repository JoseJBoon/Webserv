#!/bin/bash

set -uo pipefail

CGI=./bin/tests/cgi_test
EXIT_FAILURE=0

make_cgi()
{
	MAKE=$(make cgi_test FORK_COUNT="$1")
	if [ $? -ne 0 ]; then
			echo -e 'Error:' $MAKE
			exit 1
	fi

	if [ ! -f $CGI ]; then
		echo "Error: cgi integration program missing!"
		exit 1
	fi
}

clean_cgi()
{
	MAKE=$(make cgi_clean)
	if [ $? -ne 0 ]; then
			echo -e 'Error:' $MAKE
			exit 1
	fi
}

test_case()
{
	TEXT=$1
	METHOD=$2
	TARGET=$3
	CODE=$4

	REQUEST=$(cat <<- EOF | tr -d '\n'
		$METHOD $TARGET HTTP/1.1\r\n
		Host: local/test\r\n
		\r\n
	EOF
	)

	printf "$REQUEST" |& $CGI >&/dev/null
	EXIT_CODE=$?

	if [ $EXIT_CODE -eq $CODE ]; then
		printf " Test: %-20s \e[0;32m[OK]\e[0m\n" "$TEXT"
	else
		printf " Test: %-20s \e[0;31m[KO]\e[0m; got %s and expected %s\n" "$TEXT" "$EXIT_CODE" "$CODE"
		if [ $EXIT_FAILURE -eq 0 ]; then
			EXIT_FAILURE=1
		fi
	fi
}

# TODO:
# count failures
# count success

# test cgi with body
# have cgi script exit with different CODE
# wrap socketpair
# try execute directory, symlink

clean_cgi && make_cgi 10
printf "CGI Integration Tests: \n"
test_case "valid response" "GET" "/cgi-bin/cgi_direct_response.sh" 0
test_case "script not found" "GET" "/cgi-bin/do-not-add-me-as-a-file-please.sh" 6
test_case "no exec perms" "GET" "/cgi-bin/no_exec_perms.sh" 7
test_case "script timed out" "GET" "/cgi-bin/put_in_timeout.sh" 12
test_case "invalid repsonse" "GET" "/cgi-bin/invalid_response.sh" 13

clean_cgi && make_cgi 0
test_case "unable to fork" "GET" "/cgi-bin/cgi_direct_response.sh" 8

exit $EXIT_FAILURE
