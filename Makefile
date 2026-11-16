NAME	=	codexion
CC		=	cc
CFLAGS	=	-Wall -Wextra -Werror -pthread -g -MMD -MP -Iincludes
RM		=	rm -f
SRC_DIR	=	src
SRCS	=	$(SRC_DIR)/main.c \
			$(SRC_DIR)/code.c \
			$(SRC_DIR)/dongle.c \
			$(SRC_DIR)/heap.c	\
			$(SRC_DIR)/monitor.c \
			$(SRC_DIR)/parsing.c \
			$(SRC_DIR)/utils.c
OBJS	=	$(SRCS:.c=.o)
DEPS	=	$(SRCS:.c=.d)

all:		$(NAME)

$(NAME):	$(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

%.o:	%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJS) $(DEPS)

fclean: clean
	$(RM) $(NAME)

re:	fclean all

-include $(DEPS)

.PHONY:	all clean fclean re


