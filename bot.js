var irc = require("irc");

var config = {
    channels: ["#w"],
    server: "127.0.0.1",
    port: 8080,
    botName: "El_Manuel",
    password: "pass"
};

var bot = new irc.Client(config.server, config.botName, {
    channels: config.channels,
    port: config.port,
    password: config.password,
    debug: true
});

var channel = config.channels[0];
var hasOp = false;

bot.addListener("raw", function(m) {
    if (m.rawCommand !== "353")
        return;
    // args: [ myNick, '=', '#w', '@El_Manuel' ]
    if (m.args[2].toLowerCase() !== channel.toLowerCase())
        return;
    var nicks = m.args[3].trim().split(/ +/);
    for (var i = 0; i < nicks.length; i++) {
        if (nicks[i].toLowerCase() === "@" + config.botName.toLowerCase())
            hasOp = true;
    }
    console.log("hasOp after 353:", hasOp);
});

bot.addListener("registered", function() {
    bot.join(config.channels[0]);
});

// Learn our initial status when we join (names list, e.g. { El_Manuel: "@" })
// Keep the flag in sync if someone gives or takes our op
bot.addListener("+mode", function(chan, by, mode, argument) {
    if (mode === "o" && argument === config.botName)
        hasOp = true;
});
bot.addListener("-mode", function(chan, by, mode, argument) {
    if (mode === "o" && argument === config.botName)
        hasOp = false;
});

bot.addListener("message", function(from, to, text) {
    if (from === config.botName)
        return;
    if (to.toLowerCase() !== channel.toLowerCase())
        return;
    if (text.trim().toLowerCase() !== "please mode")
        return;

    if (!hasOp) {
        bot.say(channel, "I don't have operator.");
        return;
    }

    // Give op to the user and remove it from ourselves in one command
    bot.send("MODE", channel, "+o-o", from, config.botName);
    hasOp = false; // set now, in case the server doesn't echo the MODE back
    bot.say(channel, from + " is now an operator.");
});

bot.addListener("message", function(from, to, text) {
    if (from === config.botName)
        return;
    if (to.toLowerCase() !== channel.toLowerCase())
        return;
	var msg = text.trim().toLowerCase();
    if (msg !== "hi" && msg !== "hello")
        return;

    bot.say(channel, "Buenos dias, " + from);

});

bot.addListener("error", function(message) {
    console.error("error:", message);
});