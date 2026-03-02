/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** StyleHelper - Centralized CSS Configuration avec accessibilité
*/

#pragma once

#include <QString>

enum class ColorMode {
    NORMAL,
    PROTANOPIA,   // Rouge-Aveugle
    DEUTERANOPIA, // Vert-Aveugle
    TRITANOPIA    // Bleu-Aveugle
};

class StyleHelper {
    public:
        static QString getStyle(int fontSize, ColorMode mode) {

            // 1. Gestion des Couleurs (Daltonisme)
            QString colorSuccess = "#00FF7F";
            QString colorError = "#FF5555";
            QString colorHighlight = "cyan";
            QString colorKick = "#DC143C";      // ← NOUVELLE VARIABLE KICK
            QString colorKickText = "white";    // ← NOUVELLE VARIABLE

            switch (mode) {
                case ColorMode::PROTANOPIA:
                    colorSuccess = "#89CFF0"; 
                    colorError = "#FFD700"; 
                    colorKick = "#FFD700";       // Jaune pour rouge-aveugle
                    colorKickText = "black";
                    break;
                case ColorMode::DEUTERANOPIA:
                    colorSuccess = "#FFD700"; 
                    colorError = "#005EB8"; 
                    colorKick = "#005EB8";       // Bleu pour vert-aveugle
                    colorKickText = "white";
                    break;
                case ColorMode::TRITANOPIA:
                    colorSuccess = "#00FFFF"; 
                    colorError = "#FF0000"; 
                    colorKick = "#FF0000";       // Rouge vif pour bleu-aveugle
                    colorKickText = "white";
                    break;
                default: 
                    break;
            }

            // 2. Couleurs d'Interface (Dark Theme)
            QString bgDark        = "rgba(30, 30, 35, 230)";
            QString bgItem        = "rgba(40, 40, 45, 200)";
            QString bgHover       = "rgba(50, 50, 55, 220)";
            QString borderColor   = "rgb(60, 60, 70)";
            QString borderHover   = "rgb(90, 90, 100)";
            
            // 3. Typographie & Inputs
            QString textPrimary   = "white";
            QString textSecondary = "rgb(180, 180, 190)";
            QString inputBg       = "white";
            QString inputText     = "black";
            QString inputBorder   = "#555";

            // 4. Boutons Spéciaux (Utilise les couleurs daltonisme)
            QString btnCancelBg   = colorError;
            QString btnCancelText = "white";
            QString btnCreateBg   = colorSuccess;
            QString btnCreateText = "black";

            // 5. Bouton Ready States (Utilise les couleurs daltonisme)
            QString btnReadyBg    = colorSuccess;
            QString btnReadyText  = "black";
            QString btnNotReadyBg = colorError;
            QString btnNotReadyText = "white";

            // --- VARIABLES DE TAILLE DYNAMIQUES ---
            int fsSmall = static_cast<int>(fontSize * 0.85);
            int fsMedium = static_cast<int>(fontSize * 1.15);
            int fsLarge = static_cast<int>(fontSize * 1.30);
            int fsXLarge = static_cast<int>(fontSize * 1.70);
            int titleSize = static_cast<int>(fontSize * 2.50);


            // --- GENERATION CSS ---
            QString css = QString(

                /* ================= GLOBAL ================= */
                "QWidget { font-family: 'Arial'; font-size: %1px; color: %2; }"
                
                // Scrollbars
                "QScrollArea { border: none; background: transparent; }"
                "QScrollBar:vertical { background: rgba(40, 40, 45, 150); width: 12px; border-radius: 6px; }"
                "QScrollBar::handle:vertical { background: rgba(80, 80, 90, 200); border-radius: 6px; }"
                "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"

                /* ================= LOBBY MENU (MenuWidget) ================= */
                "MenuWidget { background-color: %3; border: 2px solid %5; border-radius: 20px; }"
                
                // Titre Principal
                "#LobbyTitle { font-size: %13px; font-weight: bold; color: %2; }"

                // Boutons Ronds
                "#RefreshBtn {"
                "    font-size: %20px;"
                "    color: #ffffffff;"
                "    border: 2px solid #ffffffff;"
                "    background: transparent;"
                "    border-radius: 25px;"
                "}"
                "#RefreshBtn:hover { background-color: rgba(0, 255, 255, 30); }"
                "#RefreshBtn:disabled { border-color: #555; color: #555; }"

                "#CreateRoomBtn {"
                "    font-size: %21px;"
                "    color: #ffffffff;"
                "    border: 2px solid #ffffffff;"
                "    background: transparent;"
                "    border-radius: 25px;"
                "    padding-bottom: 5px;"
                "}"
                "#CreateRoomBtn:hover { background-color: rgba(0, 255, 127, 60); }"

                /* ================= ROOM LIST (RoomWidget) ================= */
                "#RoomWidget { background-color: %4; border: 2px solid %5; border-radius: 10px; }"
                "#RoomWidget:hover { background-color: %6; border: 2px solid %7; }"
                
                "#RoomWidget QLabel { background: transparent; border: none; }" 

                /* ================= ROOM DETAILS ================= */
                // Liste des joueurs
                "RoomDetailsWidget QListWidget {"
                "    background-color: rgba(20, 20, 25, 180);"
                "    border: 2px solid %5;"
                "    border-radius: 10px;"
                "    color: %2; font-size: %20px; padding: 10px;"
                "}"
                "RoomDetailsWidget QListWidget::item { "
                "    padding: 0px; "
                "    border-bottom: 1px solid rgba(60, 60, 70, 100); "
                "    min-height: 50px; "
                "}"
                "RoomDetailsWidget QListWidget::item:hover { background-color: %6; }"

                // Boutons génériques
                "RoomDetailsWidget QPushButton { border-radius: 10px; font-size: %20px; font-weight: bold; padding: 15px 30px; }"

                // --- BOUTON READY avec états dynamiques ---
                "#ReadyBtn[readyState=\"ready\"] {"
                "    background-color: %22; color: %23; border: 2px solid %22;"
                "    border-radius: 10px; font-size: %20px; font-weight: bold; padding: 15px 30px;"
                "}"
                "#ReadyBtn[readyState=\"ready\"]:hover {"
                "    background-color: %22; opacity: 0.85;"
                "}"
                
                "#ReadyBtn[readyState=\"notReady\"] {"
                "    background-color: %24; color: %25; border: 2px solid %24;"
                "    border-radius: 10px; font-size: %20px; font-weight: bold; padding: 15px 30px;"
                "}"
                "#ReadyBtn[readyState=\"notReady\"]:hover {"
                "    background-color: %24; opacity: 0.85;"
                "}"

                "#PlayerItemWidget { "
                "    background: transparent; "
                "    min-height: 48px; "
                "}"

                // *** BOUTON KICK avec support daltonisme ***
                "#KickBtn {"
                "    background-color: %26;"
                "    color: %27;"
                "    border: 2px solid %26;"
                "    border-radius: 5px;"
                "    font-weight: bold;"
                "    font-size: 14px;"
                "    min-width: 60px;"
                "    max-width: 60px;"
                "    min-height: 30px;"
                "    max-height: 30px;"
                "    padding: 5px 10px;"
                "    margin-bottom: 3px;"
                "}"
                "#KickBtn:hover {"
                "    background-color: %26;"
                "    opacity: 0.7;"
                "    border: 2px solid white;"
                "}"

                /* ================= CREATION MODAL ================= */
                "#MainTitle { font-size: %21px; font-weight: bold; color: %2; margin-left: 20px; }"
                
                "#Container { background-color: %3; border: 3px solid %5; border-radius: 30px; }"
                
                // Inputs
                "QLineEdit, QSpinBox {"
                "    background-color: %8; color: %9; border: 2px solid %10;"
                "    border-radius: 15px; padding: 5px 10px; font-size: %19px; font-weight: bold;"
                "}"
                
                // Erreurs
                "#ErrorLabel, .ErrorLabel { color: %11; font-size: %18px; font-style: italic; font-weight: bold; }"
                ".SuccessLabel { color: %12; font-weight: bold; }"

                // Toggle
                "#ToggleBtn[state=\"off\"] { background-color: %11; color: white; border: 2px solid %11; border-radius: 10px; }"
                "#ToggleBtn[state=\"on\"] { background-color: %12; color: black; border: 2px solid %12; border-radius: 10px; }"

                // Boutons Bas (avec couleurs daltonisme)
                "#CancelBtn {"
                "    background-color: %14; color: %15; border: 2px solid %14; border-radius: 15px;"
                "    font-size: %20px; font-weight: bold; padding: 10px; min-width: 100px;"
                "}"
                "#CancelBtn:hover { opacity: 0.85; }"
                
                "#CreateBtn {"
                "    background-color: %16; color: %17; border: 2px solid %16; border-radius: 15px;"
                "    font-size: %20px; font-weight: bold; padding: 10px; min-width: 100px;"
                "}"
                "#CreateBtn:hover { opacity: 0.85; }"

                /* ================= NAME INPUT WIDGET ================= */
                "NameInputWidget QFrame { background-color: %3; border: 2px solid %5; border-radius: 20px; }"
                
                "NameInputWidget QPushButton {"
                "    background-color: %12; color: black; border-radius: 5px; padding: 10px 20px; font-size: %20px;"
                "}"
                "NameInputWidget QPushButton:hover { opacity: 0.85; }"

                /* ================= SETTINGS WIDGET ================= */
                "#SettingsContainer { background-color: %3; border: 2px solid %5; border-radius: 15px; }"
                "#SettingsContainer QLabel { color: %2; font-weight: bold; }"
                
                "#SettingsCloseBtn {"
                "    background-color: %14; color: %15; border: 2px solid %14; border-radius: 10px;"
                "    padding: 10px; font-weight: bold; font-size: %19px;"
                "}"
                "#SettingsCloseBtn:hover { opacity: 0.85; }"

                // ComboBox
                "QComboBox {"
                "    background-color: %8; color: %9; border: 2px solid %10;"
                "    padding: 5px; border-radius: 5px; font-weight: bold; font-size: %1px;"
                "}"
                "QComboBox::drop-down { border: none; }"
                "QComboBox::down-arrow { image: none; border-left: 2px solid %10; width: 0px; height: 0px; }"

                "QComboBox QAbstractItemView {"
                "    background-color: %4; color: %2; selection-background-color: %12;"
                "    selection-color: black; border: 1px solid %5; outline: none;"
                "}"
                
                "QSlider::groove:horizontal { border: 1px solid #999; height: 8px; background: rgba(0,0,0,0.3); margin: 2px 0; border-radius: 4px; }"
                "QSlider::handle:horizontal { background: %12; border: 1px solid #5c5c5c; width: 18px; margin: -5px 0; border-radius: 9px; }"

                /* ================= CHAT SYSTEM ================= */
                "#ChatWidget { background-color: rgba(20, 20, 25, 240); border: 2px solid %5; border-radius: 10px; }"
                "#ChatHistory { background-color: rgba(0, 0, 0, 0.3); border: none; border-radius: 5px; color: %2; font-size: %20px; padding: 5px; }"
                "#ChatInput { background-color: %8; color: %9; border: 2px solid %10; border-radius: 15px; padding: 5px 10px; }"
                "#ChatSendBtn { background-color: %16; color: %17; border: none; border-radius: 15px; font-weight: bold; padding: 5px 15px; }"
                "#ChatSendBtn:hover { opacity: 0.85; }"

                "#ChatToggleBtn { background-color: rgba(60, 60, 70, 200); color: white; border: 2px solid %5; border-radius: 20px; font-size: %20px; padding: 5px 10px; }"

            )
            .arg(fontSize)          // %1  : Base Size
            .arg(textPrimary)       // %2
            .arg(bgDark)            // %3
            .arg(bgItem)            // %4
            .arg(borderColor)       // %5
            .arg(bgHover)           // %6
            .arg(borderHover)       // %7
            .arg(inputBg)           // %8
            .arg(inputText)         // %9
            .arg(inputBorder)       // %10
            .arg(colorError)        // %11
            .arg(colorSuccess)      // %12
            .arg(titleSize)         // %13 : Huge Size
            .arg(btnCancelBg)       // %14 (utilise colorError)
            .arg(btnCancelText)     // %15
            .arg(btnCreateBg)       // %16 (utilise colorSuccess)
            .arg(btnCreateText)     // %17

            .arg(fsSmall)           // %18 : Petit (Error)
            .arg(fsMedium)          // %19 : Moyen (Input)
            .arg(fsLarge)           // %20 : Grand (Btn/List)
            .arg(fsXLarge)          // %21 : Très Grand (SubTitle)
            .arg(btnReadyBg)        // %22 (READY - utilise colorSuccess)
            .arg(btnReadyText)      // %23
            .arg(btnNotReadyBg)     // %24 (NOT READY - utilise colorError)
            .arg(btnNotReadyText)   // %25
            .arg(colorKick)         // %26 ← NOUVELLE VARIABLE KICK BG
            .arg(colorKickText);    // %27 ← NOUVELLE VARIABLE KICK TEXT

            return css;
        }
};