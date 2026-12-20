NAME    = ircserv
SRC     = main.cpp parsing/parsing.cpp channel/channel.cpp client/client.cpp server/server.cpp \
          commands/command.cpp
CXX     = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -g

OBJ_DIR = obj
OBJS    = $(addprefix $(OBJ_DIR)/, $(SRC:.cpp=.o))

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	@rm -rf $(OBJ_DIR)
	@rm -f bot

fclean: clean
	@rm -f $(NAME)

re: fclean all

bot:
	$(CXX) $(CXXFLAGS) CPP_bot.cpp -o bot

run:
	@./$(NAME) 8080 pass

.PHONY: all clean fclean re