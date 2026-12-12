#include "game/Story.h"

namespace sr::story {

const std::vector<std::string>& intro() {
    static const std::vector<std::string> lines = {
        "LONG AGO, THE SKY FOLK MOVED UP ABOVE THE CLOUDS.",
        "THE NIGHTS UP HERE ARE LONG, AND VERY DARK,",
        "SO LIGHTHOUSES GUIDE EVERYONE SAFELY HOME.",
        "",
        "BUT EVERY NIGHT THEIR FIRES BURN A LITTLE LOWER,",
        "AND LITTLE SPARKS OF LIGHT DRIFT AWAY ON THE WIND.",
        "",
        "THAT IS WHERE YOU COME IN.",
        "",
        "YOU ARE LITTLE LANTERN.",
        "GATHER THE STRAY LIGHT, CARRY IT HOME,",
        "AND KEEP THE LIGHTHOUSES GLOWING.",
    };
    return lines;
}

const std::string& relitLine(int level) {
    static const std::vector<std::string> lines = {
        "THE FERRY BOATS CAN FIND THEIR WAY HOME AGAIN.",
        "THE ORCHARD ISLAND WAKES UP TO ITS WARM GLOW.",
        "A KETTLE IS WHISTLING SOMEWHERE NEARBY.",
        "THE MARKET RINGS ITS LITTLE BELLS FOR YOU.",
        "SOMEONE ON THE NEXT ISLAND WAVES A LANTERN BACK.",
        "THE CHILDREN AT THE SPIRE CHEER FROM THEIR WINDOWS.",
        "THE BAKERY LEAVES A WARM BUN ON THE STEP FOR YOU.",
        "THE SKY FOLK SLEEP SOUNDLY TONIGHT.",
        "THE BIRDS COME BACK TO ROOST BY THE LIGHT.",
        "ONE MORE LIGHT GLOWING. THE SKY FEELS LIKE HOME.",
    };
    const int i = (level - 1) % static_cast<int>(lines.size());
    return lines[static_cast<size_t>(i < 0 ? 0 : i)];
}

} // namespace sr::story
