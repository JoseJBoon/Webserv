NAME	:= webserv
CC		:= c++ -std=c++17
CXXFLAGS:= -Wall -Wextra -Werror
CXXINC	:= -I./include
CXXEXTRA:=
D_FLAGS	:= -MMD -MP
SRC_DIR	:= src/
BIN		:= bin/
SRCS	:= main.cpp EpollManager.cpp Logger.cpp signal.cpp
OBJS	:= $(SRCS:%.cpp=$(BIN)%.o)
DEPS	:= $(SRCS:%.cpp=$(BIN)%.d)
SRCS	:= $(addprefix $(SRC_DIR), $(SRCS))

all: $(NAME)

debug: CXXEXTRA += -g3 -DDEBUG
debug: $(NAME)

$(NAME): $(BIN) $(OBJS)
	$(CC) $(CXXEXTRA) $(OBJS) -o $(NAME)

-include $(DEPS)

%/:
	mkdir $@

$(BIN)%.o: $(SRC_DIR)%.cpp
	$(CC) $(CXXFLAGS) $(CXXEXTRA) $(CXXINC) $(D_FLAGS) -o $@ -c $<

test:
	$(CC) -std=c++17 -Wall -Wextra -Werror -DUNIT_TEST\
		tests/catch_amalgamated.cpp \
		tests/test_glue.cpp \
		tests/test_epollmanager.cpp \
		src/EpollManager.cpp \
		-Iinclude -Itests \
		-o tests/run_tests
	./tests/run_tests


clean:
	$(RM) $(OBJS) $(DEPS)
	$(RM) -r bin

fclean: clean
	$(RM) $(NAME)
	$(RM) tests/run_tests

re: fclean all

.PHONY: all clean fclean re test debug
