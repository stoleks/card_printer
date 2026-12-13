#include <chrono>
#include <iostream>
#include <filesystem>
#include <PDFPage.h>
#include <PageContentContext.h>
#include <SFML/Graphics/Image.hpp>
#include <sgui/Resources/IconsFontAwesome7.h>

#include "chrono.h"
#include "app/Application.h"
#include "cards/Informations.h"
#include "cards/DeckFunctions.h"
#include "cards/GraphicalParts.h"
#include "cards/DisplayFunctions.h"
#include "serialization/CardLoading.h"
#include "scenes/CardPrinter.h"

////////////////////////////////////////////////////////////
void CardPrinter::menu (
  CommonAppData& app,
  CardEditor& editor,
  const Files& files)
{
  if (app.gui.beginWindow (app.layout.get <sgui::Window> ("editionMenu"))) {
    // print cards
    exportCardsToPdf (app, editor, files);
    // formats selection and print options
    chooseCardsFormat (app);
    renderOptions (app);
    app.gui.endWindow ();
  }
}

////////////////////////////////////////////////////////////
void CardPrinter::renderOptions (CommonAppData& app)
{
  // set zoom for card gui
  const auto zoomText = format (app.texts.get ("zoomValue"), ICON_FA_MAGNIFYING_GLASS, zoom);
  app.gui.slider (zoom, 0.5f, 3.f, {.description = zoomText});
  const auto shiftText = format (app.texts.get ("baseShift"), baseShift.x, baseShift.y);
  app.gui.inputVector2 (baseShift, {.description = shiftText});
  m_cardsShift = zoom * app.gui.textHeight () * baseShift;
  app.gui.separation ();

  // resolution app.texts.get ("cardResolution")
  auto& resolution = m_page.resolution;
  const auto resolutionText = format (app.texts.get ("cardRes"), resolution);
  app.gui.slider (resolution, 75.f, 300.f, {.description = resolutionText});
  app.gui.inputNumber (resolution);
  resolution = std::round (resolution);

  // card padding
  app.gui.text (format (app.texts.get ("cardPadding"), m_lattice.padding.x, m_lattice.padding.y));
  auto optimalWidth = 0.f;
  const auto initialPadding = m_lattice.padding;
  app.gui.slider (m_lattice.padding.x, 0.f, 3.f);
  optimalWidth += app.gui.lastSpacing ().x;
  app.gui.sameLine ();
  app.gui.slider (m_lattice.padding.y, 0.f, 3.f, {.description = app.texts.get ("cardPaddingLegend")});
  const auto paddingDifference = initialPadding - m_lattice.padding;
  if (paddingDifference.lengthSquared () > 0.01f) {
    computeLattice ();
  }
  optimalWidth += app.gui.lastSpacing ().x + 3.f*app.gui.textHeight ();
  app.optimalMenuWidth = optimalWidth / app.windowWidth;

  // page padding
  const auto pagePadding = pixelToMillim (m_page.padding, m_page.resolution);
  app.gui.text (format (app.texts.get ("pagePadding"), pagePadding.x, pagePadding.y));
  const auto pageSize = sf::Vector2u (computePageSize ());
  app.gui.text (format (app.texts.get ("pageSize"), pageSize.x, pageSize.y));
}

////////////////////////////////////////////////////////////
void CardPrinter::chooseCardsFormat (CommonAppData& app)
{
  // recto verso ?
  app.gui.checkBox (m_isRectoVerso, {.description = app.texts.get ("printBack")});

  // choose paper orientation
  if (app.gui.button (format (app.texts.get ("rotatePage"), ICON_FA_ROTATE))) {
    if (m_page.orientation == PaperOrientation::Landscape) {
      m_page.orientation = PaperOrientation::Portrait;
    } else {
      m_page.orientation = PaperOrientation::Landscape;
    }
    updateCameraForOrientation (app);
  }

  // cards' format selection
  app.gui.text (format (app.texts.get ("cardFormat"), ICON_FA_FILE));
  app.gui.setAnchor ();
  app.gui.sameLine ();
  const auto formatName = app.gui.comboBox (app.formatNames);
  if (m_lattice.format != PaperFormatNames.at (formatName)) {
    m_lattice.format = PaperFormatNames.at (formatName);
    computeLattice ();
  }
  app.gui.backToAnchor ();
  app.gui.separation ();
}

////////////////////////////////////////////////////////////
void CardPrinter::exportCardsToPdf (
  CommonAppData& app,
  CardEditor& editor,
  const Files& files)
{
  if (app.gui.button (format (app.texts.get ("print"), ICON_FA_FILE_PDF))) {
    if (!m_isPrinting) {
      m_isPrinting = true;
      m_pageIndex = 0u;
      // we need this to print the right amount of cards
      editor.cardsCount = editor.cards.view <const CardElements, const CardIdentifier> ().size_hint ();
    }
  }
  app.gui.sameLine ();
  app.gui.progressBar (m_advancement);
  printAllPages (app, editor, files);
  app.gui.separation ();
}

////////////////////////////////////////////////////////////
void CardPrinter::printAllPages (
  CommonAppData& app,
  CardEditor& editor,
  const Files& files)
{
  // do nothing if we are not printing pages
  if (!m_isPrinting) return;

  // start pdf
  const auto directory = projectFilePath (files.userActiveProj.outputFolder, files);
  const auto path = directory + "/" + files.userActiveProj.outputPdf;
  std::filesystem::create_directory (directory);
  if (m_pageIndex == 0u) {
    m_totalTime.restart ();
    m_pdfWriter = std::make_unique <PDFWriter> ();
    m_pdfWriter->StartPDF (path + ".pdf", ePDFVersion13);
  }

  // draw page one by one with their back
  printPage (app, editor, path + std::to_string (2*m_pageIndex) + ".jpg");
  if (m_isRectoVerso) {
    printPage (app, editor, path + std::to_string (2*m_pageIndex + 1) + ".jpg", true);
  }
  m_pageIndex++;

  // display print advancement
  const auto cardsPerPage = m_lattice.countPerPage.x * m_lattice.countPerPage.y;
  const uint32_t cardsPrinted = m_pageIndex * cardsPerPage;
  m_advancement = sgui::clamp (0.f, 1.f, static_cast<float> (cardsPrinted) / static_cast <float> (editor.cardsCount));
  spdlog::info ("Printing page {}, printed {}/{} cards", m_pageIndex, sgui::clamp (0u, editor.cardsCount, cardsPrinted), editor.cardsCount);
  
  // end pdf
  if (cardsPrinted >= editor.cardsCount) {
    m_isPrinting = false;
    m_pdfWriter->EndPDF ();
    printTime (m_totalTime, "printing all cards to pdf");
    spdlog::info ("Cards saved at {}.pdf", path);
  }
}

////////////////////////////////////////////////////////////
void CardPrinter::printPage (
  CommonAppData& app,
  CardEditor& editor,
  const std::string& path,
  const bool verso)
{
  // draw page and then print it on a pdf page
  if (drawCards (app, editor, path, verso)) {
    m_clock.restart ();
    // create a A4 page with the right orientation
    auto pdfPage = std::make_unique <PDFPage> ();
    auto pageWidth = 595;
    auto pageHeight = 842;
    const auto imageDimensions = m_pdfWriter->GetImageDimensions (path);
    if (imageDimensions.first > imageDimensions.second) {
      std::swap (pageWidth, pageHeight);
    }
    pdfPage->SetMediaBox (PDFRectangle (0, 0, pageWidth, pageHeight));

    // add card image that takes the whole page
    auto options = AbstractContentContext::ImageOptions ();
    options.transformationMethod = AbstractContentContext::eFit;
    options.boundingBoxWidth = pageWidth;
    options.boundingBoxHeight = pageHeight;
    options.fitProportional = true;

    // draw image and close pdf
    auto cxt = m_pdfWriter->StartPageContentContext (pdfPage.get ());
    cxt->DrawImage (0, 0, path, options);
    m_pdfWriter->EndPageContentContext (cxt);
    m_pdfWriter->WritePage (pdfPage.get ());
    printTime (m_clock, "drawing image to pdf");
  }
}

////////////////////////////////////////////////////////////
bool CardPrinter::drawCards (
  CommonAppData& app,
  CardEditor& editor,
  const std::string& path,
  const bool verso)
{
  // set-up cards and print them
  auto& image = m_image;
  app.cardPrint.setView (image.getDefaultView ());
  app.cardPrint.setStyle (app.style);
  app.cardPrint.setScreenSize (sf::Vector2f (image.getSize ()));
  displayCardsInLattice (app.cardPrint, app, editor, m_pageIndex, false, verso);

  // draw cards on a texture
  m_image.clear (sf::Color::White);
  m_image.draw (app.cardPrint);
  m_image.display ();

  // print cards to an image
  m_clock.restart ();
  const auto printed = image.getTexture ().copyToImage ().saveToFile (path);
  printTime (m_clock, "writing cards to a .jpg");
  return printed;
}

////////////////////////////////////////////////////////////
void CardPrinter::displayCardsInLattice (
  sgui::Gui& gui,
  CommonAppData& app,
  CardEditor& editor,
  const uint32_t pageIndex,
  const bool onScreen,
  const bool verso)
{
  // go to first card skipping model
  const auto firstCardIndex = m_lattice.countPerPage.x * m_lattice.countPerPage.y * pageIndex;
  ::goToCard (editor.activeCard, editor.cards, firstCardIndex);
  const auto firstCard = editor.activeCard;

  // open a window if we display card on screen
  auto shift = sf::Vector2f ();
  gui.beginFrame ();
  if (onScreen) {
    auto& layout = app.layout.get <sgui::Window> ("displayCards");
    layout.options.aspect.state = sgui::ItemState::Hovered;
    app.gui.beginWindow (layout, app.texts);
    shift = app.gui.cursorPosition () - m_cardsShift;
  }
  // draw cards
  const auto cardSize = cardSizeInPixel (m_lattice.format, m_page.resolution);
  // cards position can be either recto or verso
  const auto& cardsPositions = verso ? m_lattice.versoPositions : m_lattice.rectoPositions;
  auto& parts = editor.cards.get <GraphicalParts> (editor.cardModel);
  for (const auto& cardPos : cardsPositions) {
    // check that we are not looping back to the start of the deck
    if (editor.activeCard < firstCard) break;
    // set card position and size
    const auto cardBox = sf::FloatRect (cardPos, cardSize);
    auto cardPanel = sgui::Panel ({
      .position = cardBox.position + shift, 
      .size = gui.normalizeSize (cardBox.size),
      .isVisible = false,
      .isScrollable = false
    });
    editor.cards.get <CardFormat> (editor.activeCard).size = m_lattice.format;
    // draw card decorations
    gui.beginPanel (cardPanel);
    ::drawCardDecoration (gui, editor.cards, parts, editor.activeCard, app.texts, verso);
    gui.endPanel ();
    // go to next card
    ::swipeToNextCard (editor.activeCard, editor.cards);
  }
  // close window if we are on screen
  if (onScreen) {
    app.gui.endWindow ();
  }
  gui.endFrame ();
}

////////////////////////////////////////////////////////////
void CardPrinter::computeLattice ()
{
  // Initialize render texture and compute page size
  const auto pageSize = computePageSize ();
  if (!m_image.resize (sf::Vector2u (pageSize))) {
    spdlog::warn ("Failed to initialize render texture");
  }

  // compute card size, their orientations are always in portrait
  const auto cardSize = cardSizeInPixel (m_lattice.format, m_page.resolution);
  const auto cardPadding = millimToPixel (m_lattice.padding, m_page.resolution);

  // compute page padding to center cards
  m_lattice.countPerPage = sf::Vector2u (pageSize.componentWiseDiv (cardSize + cardPadding));
  const auto totalCardSize = sf::Vector2f (m_lattice.countPerPage).componentWiseMul (cardSize + cardPadding) - cardPadding;
  m_page.padding = 0.5f * (pageSize - totalCardSize);

  // clear previous cards
  m_lattice.rectoPositions.clear ();
  m_lattice.versoPositions.clear ();

  // compute cards position according to padding
  const auto topLeftPos = computeTextPosition ();
  const auto topRightPos = topLeftPos + sf::Vector2f {(cardSize.x + cardPadding.x)*(m_lattice.countPerPage.x - 1u), 0.f};
  const auto verticalShift = sf::Vector2f {0.f, cardSize.y + cardPadding.y};
  auto rectoLastPosition = topLeftPos;
  auto versoLastPosition = topRightPos;
  for (auto i = 0u; i < m_lattice.countPerPage.y; i++) {
    for (auto j = 0u; j < m_lattice.countPerPage.x; j++) {
      m_lattice.rectoPositions.push_back (rectoLastPosition);
      m_lattice.versoPositions.push_back (versoLastPosition);
      rectoLastPosition.x += cardSize.x + cardPadding.x;
      versoLastPosition.x -= cardSize.x + cardPadding.x;
    }
    rectoLastPosition = topLeftPos +  static_cast<float> (i + 1u) * verticalShift;
    versoLastPosition = topRightPos + static_cast<float> (i + 1u) * verticalShift;
  }
}

////////////////////////////////////////////////////////////
void CardPrinter::updateCameraForOrientation (CommonAppData& app)
{
  // update page orientation
  if (m_page.orientation == PaperOrientation::Landscape) {
    zoom = 2.25f;
    baseShift = { 3.5f, 9.f };
  } else {
    zoom = 1.5f;
    baseShift = app.layout.get <sf::Vector2f> ("cardsShift");
  }
}
 
////////////////////////////////////////////////////////////
sf::Vector2f CardPrinter::computePageSize () const
{
  // substract page padding and use the correct orientation
  auto pageSize = millimToPixel (PaperFormatInMillimeter.at (m_page.format), m_page.resolution);
  if (m_page.orientation == PaperOrientation::Landscape) {
    std::swap (pageSize.x, pageSize.y);
  }
  return pageSize;
}

////////////////////////////////////////////////////////////
sf::Vector2f CardPrinter::computeTextPosition () const
{
  // use the correct orientation for padding
  auto textPosition = m_page.padding;
  if (m_page.orientation == PaperOrientation::Landscape) {
    std::swap (textPosition.x, textPosition.y);
  }
  return textPosition;
}
