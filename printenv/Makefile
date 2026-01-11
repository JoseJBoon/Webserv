CC		:= cc
CFLAGS	:= -Werror -Wextra -Wall
CINC	:= -I include/

NAME	:= printenv
BIN		:= bin/
SRCS	:= main.c cstring.c bit_operation.c
OBJS	:= $(SRCS:%.c=$(BIN)%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $^ -o $@

$(BIN)%.o: src/%.c | $(BIN)
	$(CC) $(CFLAGS) $(CINC) -o $@ -c $<

%/:
	mkdir $@

clean:
	$(RM) $(OBJS)

fclean: clean
	$(RM) -r $(BIN) $(NAME)

re: fclean all

.PHONY: all clean fclean re
.SECONDARY: $(BIN)
