# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: ft_ls                                      +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/03/10 00:00:00 by ft_ls             #+#    #+#              #
#    Updated: 2026/03/10 00:00:00 by ft_ls            ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME	= ft_ls
CC		= gcc
CFLAGS	= -Wall -Wextra -Werror -MMD -MP \
		  -I./include \
		  -I./libft \
		  -I./libft/ft_printf \
		  -I./libft/ft_printf/libft

LIBFT_DIR  = ./libft
LIBFT_A    = $(LIBFT_DIR)/libft.a

SRCS	= src/main.c \
		  src/error.c \
		  src/parse_options.c \
		  src/list_entries.c \
		  src/sort_entries.c \
		  src/format_basic.c \
		  src/format_long.c \
		  src/print_output.c \
		  src/recurse.c

OBJS	= $(SRCS:.c=.o)
DEPS	= $(SRCS:.c=.d)

all: $(LIBFT_A) $(NAME)

$(LIBFT_A):
	$(MAKE) -C $(LIBFT_DIR) all

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) -o $(NAME) $(OBJS) $(LIBFT_A)

-include $(DEPS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	$(MAKE) -C $(LIBFT_DIR) clean
	rm -f $(OBJS) $(DEPS)

fclean: clean
	$(MAKE) -C $(LIBFT_DIR) fclean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
