#include "game/Story.h"

namespace sr::story {

const std::vector<std::string>& intro() {
    static const std::vector<std::string> lines = {
        "THE WORLD BELOW THE CLOUDS IS A WASTELAND.",
        "WHAT IS LEFT OF US LIVES ABOVE THEM, IN THE SKY.",
        "",
        "BUT ABOVE THE CLOUDS IT IS ALWAYS DARK,",
        "AND ONLY THE LIGHTHOUSES HOLD THE DARK BACK.",
        "THEY MUST BE KEPT BURNING... OR ELSE.",
        "",
        "ONE BY ONE, THEY ARE GOING OUT.",
        "",
        "YOU ARE THE LAST SCAVENGER.",
        "GATHER THE LIGHT. CARRY IT TO THE LIGHTHOUSE.",
        "KEEP THEM BURNING.",
    };
    return lines;
}

const std::string& relitLine(int level) {
    static const std::vector<std::string> lines = {
        "THE FIRST BEACON BURNS AGAIN. THE FERRY ROUTES CAN SEE.",
        "THE ORCHARD TERRACES WAKE UP IN ITS GLOW.",
        "SHIPS CAN FIND THE OLD HARBOUR AGAIN.",
        "THE MARKET RINGS ITS BELLS FOR THE FIRST TIME IN YEARS.",
        "SOMEONE ON THE NEXT ISLAND IS WAVING A LANTERN BACK.",
        "THE CHILDREN OF THE SPIRE SEE THE SUN-COLOURED SKY.",
        "THE ARCHIVE LIGHTS ITS WINDOWS. THEY REMEMBER YOUR NAME.",
        "THE DARK DRAWS BACK, A LITTLE. IT WILL BE BACK.",
        "FURTHER OUT, FEWER LIGHTS. KEEP GOING.",
        "ANOTHER LIGHT HOLDS. THE SKY IS A LITTLE LESS EMPTY.",
    };
    const int i = (level - 1) % static_cast<int>(lines.size());
    return lines[static_cast<size_t>(i < 0 ? 0 : i)];
}

} // namespace sr::story
