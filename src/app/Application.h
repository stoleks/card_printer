#pragma once

#include <memory>
#include <SFML/System/Clock.hpp>

#include "app/FilesData.h"
#include "app/CommonData.h"
#include "scenes/CardEditor.h"
#include "scenes/CardPrinter.h"
#include "scenes/ProjectSelection.h"

struct GraphicalParts;

/**
 * Main application
 */
class Application {
public:
  Application (sf::RenderWindow& window);
  void initialize ();
  void events (const std::optional<sf::Event>& event);
  void update (const sf::Time& dt);
  void draw ();
  // load cards gui, texture and data
  void loadCardsGui ();
  void generateTexture ();
  void loadCardsData ();
public:
  CardEditor editor = {};
  CardPrinter printer = {};
  ProjectSelection projects = {};
  CommonAppData app = {};
  Files files = {};
private:
  // set sub windows width and open options if asked
  void setWindowsWidth (); 
  // close or concatene texture
  void options ();
private:
  // resources
  sf::RenderWindow& m_window;
  std::unique_ptr <sf::Font> m_font;
  std::unique_ptr <sf::Font> m_cardFont;
  std::unique_ptr <sf::Texture> m_texture;
  std::unique_ptr <sf::Texture> m_cardTexture;
  sgui::SoundHolder m_sounds;
  sgui::TextureAtlas m_atlas;
  sgui::TextureAtlas m_cardAtlas;
  // for menu
  Scenes m_activeMenu = Scenes::ProjectSelection;
};

/**
 * Get all image files in a folder
 */
std::vector <std::string> getImagesFileName (const std::string& directory);
