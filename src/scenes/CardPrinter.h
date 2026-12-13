#pragma once

#include <string>
#include <cstdint>
#include <PDFWriter.h>

#include "cards/PaperFormats.h"

// forward declaration
struct CommonAppData;

/**
 * @brief : store data for page format, padding and resolution
 */
struct PrintInformation {
  float resolution = 200.f;
  sf::Vector2f padding = { 7.f, 10.f };
  PaperFormat format = PaperFormat::A4;
  PaperOrientation orientation = PaperOrientation::Portrait;
  PaperOrientation oldOrientation = PaperOrientation::Portrait;
};

/**
 * @brief : store data for card lattice in a page
 */
struct CardLattice {
  sf::Vector2u countPerPage = {};
  sf::Vector2f padding = {};
  PaperFormat format = PaperFormat::Poker;
  std::vector <sf::Vector2f> rectoPositions;
  std::vector <sf::Vector2f> versoPositions;
};

////////////////////////////////////////////////////////////
/**
 * @brief : store data for card print (position, padding, format, etc.)
 */
class CardPrinter {
public:
  /**
   * @brief Display printer menu with print options
   */
  void menu (
      CommonAppData& app,
      CardEditor& editor,
      const Files& files);
  /**
   * @brief Display all cards in a regular lattice next to the print options
   */
  void displayCardsInLattice (
      sgui::Gui& gui,
      CommonAppData& app, 
      CardEditor& editor,
      const uint32_t pageIndex = 0u,
      const bool onScreen = true,
      const bool verso = false);
public:
  float zoom = 1.5f;
  sf::Vector2f baseShift = {4.f, 7.f};
private:
  // Choose render options (orientation, size of cards, etc.)
  void renderOptions (CommonAppData& app);
  // choose card format and if cards are printed double-sided
  void chooseCardsFormat (CommonAppData& app);
  // pdf export
  void exportCardsToPdf (CommonAppData& app, CardEditor& editor, const Files& files);
  // print all pages
  void printAllPages (CommonAppData& app, CardEditor& editor, const Files& files);
  // print a page to pdf
  void printPage (CommonAppData& app, CardEditor& editor, const std::string& path, const bool verso = false);
  // draw cards on a image
  bool drawCards (CommonAppData& app, CardEditor& editor, const std::string& path, const bool verso = false);
  // compute cards positions in a lattice that fit on the page dimension
  void computeLattice ();
  // update page orientation if required
  void updateCameraForOrientation (CommonAppData& app);
  // compute page size with the correct orientation
  sf::Vector2f computePageSize () const;
  // compute text position with the right orientation
  sf::Vector2f computeTextPosition () const;
private:
  bool m_isRectoVerso = true;     // do we print verso of the cards ?
  bool m_isPrinting = false;      // is printer currently printing ?
  uint32_t m_pageIndex = 0u;      // current page being printed
  float m_advancement = 0.f;      // percent of pages printed
  CardLattice m_lattice = {};     // cards positions in a page
  PrintInformation m_page = {};   // page format information
  sf::Vector2f m_cardsShift = {}; // shift in the gui
  sf::RenderTexture m_image;      // page are printed into this before merge in pdf
  sf::Clock m_clock;  
  sf::Clock m_totalTime;
  std::unique_ptr <PDFWriter> m_pdfWriter; 
};
