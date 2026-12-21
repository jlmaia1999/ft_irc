NAME     = ircserv
BOT_NAME = ircbot

SRC      = main.cpp parsing/parsing.cpp channel/channel.cpp client/client.cpp \
           server/server.cpp commands/command.cpp
BOT_SRC  = bot/main.cpp bot/bot.cpp parsing/parsing.cpp

CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -g

OBJ_DIR  = obj
OBJS     = $(addprefix $(OBJ_DIR)/, $(SRC:.cpp=.o))
BOT_OBJS = $(addprefix $(OBJ_DIR)/, $(BOT_SRC:.cpp=.o))

all: $(NAME) $(BOT_NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BOT_NAME): $(BOT_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	@rm -rf $(OBJ_DIR)

fclean: clean
	@rm -f $(NAME) $(BOT_NAME)

re: fclean all

run: $(NAME)
	@./$(NAME) 8080 pass

run_bot: $(BOT_NAME)
	@./$(BOT_NAME) 127.0.0.1 8080 pass

rerun: re run

.PHONY: all clean fclean re run run_bot rerun