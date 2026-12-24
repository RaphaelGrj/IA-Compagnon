// Liaison Bluetooth avec le téléphone. La carte se présente à l'appli Gadgetbridge (Android,
// libre) comme une montre « Bangle.js » : service série Nordic, une ligne par message.
#pragma once
#include <stdint.h>
#include <string>

void phoneStart(uint32_t pin);              // pin : le code à 6 chiffres demandé à l'appairage
void phoneStop();
bool phoneLinked();                         // un téléphone appairé est connecté
bool phonePoll(std::string &line);          // la prochaine ligne reçue
void phoneSend(const std::string &json);
void phoneForget();                         // oublie les téléphones appairés
