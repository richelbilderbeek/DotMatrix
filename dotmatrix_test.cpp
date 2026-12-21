// Tests all classes and dialogs, used to measure the code coverage
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <QApplication>
#include <QFile>
#include <QImage>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>

#include "dotmatrixchar.h"
#include "dotmatrixmenudialog.h"
#include "dotmatrixstring.h"
#include "dotmatrixtext.h"
#include "qtdotmatrixmenudialog.h"
#include "qtdotmatrixmultilinemaindialog.h"
#include "qtdotmatrixsinglelinemaindialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_dot_matrix_char()
{
  // All characters, including the ones that have no dot matrix
  for (int i = 0; i != 128; ++i)
  {
    const char c = static_cast<char>(i);
    const ribi::DotMatrixChar m(c);
    check(m.GetChar() == c, "GetChar");
    check(m.GetMatrixWidth() == 5, "GetMatrixWidth");
    check(m.GetMatrixHeight() == 7, "GetMatrixHeight");
    std::stringstream s;
    s << m;
    check(s.str().size() == 7 * 5 + 6, "operator<< shows all dots");
  }
  const ribi::DotMatrixChar space(' ');
  const ribi::DotMatrixChar exclamation_mark('!');
  check(!space.GetMatrix(2, 1), "A space has no dots");
  check(exclamation_mark.GetMatrix(2, 1), "An exclamation mark has dots");
  const auto image = exclamation_mark.CreateImage();
  check(image->width() == 5 && image->height() == 7, "CreateImage");
  check(image->pixel(2, 1) == qRgb(0, 0, 0), "A dot is black");
  check(image->pixel(0, 0) == qRgb(255, 255, 255), "No dot is white");
  check(!ribi::DotMatrixChar::GetVersion().empty(), "DotMatrixChar::GetVersion");
  check(!ribi::DotMatrixChar::GetVersionHistory().empty(), "DotMatrixChar::GetVersionHistory");
}

void test_dot_matrix_string()
{
  ribi::TestDotMatrixString();
  const ribi::DotMatrixString empty;
  check(empty.GetMatrixWidth() == 0, "An empty string has width zero");
  check(empty.GetString().empty(), "An empty string has no text");
  const ribi::DotMatrixString m("Hi", 1);
  check(m.GetString() == "Hi", "GetString");
  check(m.GetMatrixWidth() == 2 * (5 + 1), "GetMatrixWidth includes the spacing");
  check(m.GetMatrixHeight() == 7 + 1, "GetMatrixHeight includes the spacing");
  check(!m.GetMatrix(5, 0), "The spacing has no dots");
  check(!m.GetMatrix(0, 7), "The spacing below has no dots");
  check(m.CreateImage()->width() == m.GetMatrixWidth(), "CreateImage");
  std::stringstream s;
  s << m;
  check(!s.str().empty(), "operator<<");
  check(!ribi::DotMatrixString::GetVersion().empty(), "DotMatrixString::GetVersion");
  check(!ribi::DotMatrixString::GetVersionHistory().empty(), "DotMatrixString::GetVersionHistory");
}

void test_dot_matrix_text()
{
  const ribi::DotMatrixText empty( {}, 1);
  check(empty.GetMatrixWidth() == 0, "An empty text has width zero");
  check(empty.GetMatrixHeight() == 0, "An empty text has height zero");
  const ribi::DotMatrixText m( {"Hello", "Hi"}, 1);
  check(m.GetText() == std::vector<std::string>( {"Hello", "Hi"} ), "GetText");
  check(m.GetMatrixWidth() == 5 * (5 + 1), "GetMatrixWidth is the width of the longest line");
  // A line is the height of a DotMatrixString (which includes the spacing), plus the spacing
  check(m.GetMatrixHeight() == 2 * (7 + 1 + 1), "GetMatrixHeight");
  check(!m.GetMatrix(29, 9), "Right of a shorter line, there are no dots");
  check(m.GetMatrix(0, 9) == ribi::DotMatrixChar('H').GetMatrix(0, 0), "The first dot of the second line");
  check(!m.GetMatrix(0, 7), "The spacing between the lines has no dots");
  check(m.CreateImage()->height() == m.GetMatrixHeight(), "CreateImage");
  const ribi::DotMatrixText inverted( {"Hi"}, 0, ribi::DotMatrixText::ColorSystem::inverted);
  // The top-middle of an 'H' has no dot, so it is black when inverted
  check(!ribi::DotMatrixChar('H').GetMatrix(2, 0), "The top-middle of an H has no dot");
  check(inverted.CreateImage()->pixel(2, 0) == qRgb(0, 0, 0), "Inverted colors");
  std::stringstream s;
  s << m;
  check(!s.str().empty(), "operator<<");
  check(!ribi::DotMatrixText::GetVersion().empty(), "DotMatrixText::GetVersion");
  check(!ribi::DotMatrixText::GetVersionHistory().empty(), "DotMatrixText::GetVersionHistory");
}

void test_menu_dialog()
{
  ribi::DotMatrixMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"DotMatrix", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"DotMatrix", "-t", "Hello"} ) == 0, "Show a text");
  check(d.Execute( {"DotMatrix", "--text", "Hello", "--spacing", "2", "-i"} ) == 0, "Show a text silently");
  const std::string filename = "dotmatrix_test.png";
  check(d.Execute( {"DotMatrix", "-t", "Hello", "-f", filename, "--silent"} ) == 0, "Save to file");
  check(QFile::exists(filename.c_str()), "The file is created");
  std::remove(filename.c_str());
  check(d.Execute( {"DotMatrix", "-x"} ) == 1, "No text");
  check(d.Execute( {"DotMatrix", "-x", "-i"} ) == 1, "No text, silently");
  check(d.Execute( {"DotMatrix", "-t", "Hello", "-s", "-1"} ) == 1, "Negative spacing");
  check(d.Execute( {"DotMatrix", "-t", "Hello", "-s", "-1", "-i"} ) == 1, "Negative spacing, silently");
  check(d.Execute( {"DotMatrix", "-t", "Hello", "-s", "x"} ) == 1, "Invalid spacing");
  check(d.Execute( {"DotMatrix", "-t", "Hello", "-s", "x", "-i"} ) == 1, "Invalid spacing, silently");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_menu_dialog()
{
  ribi::QtDotMatrixMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start_single_line")->click();
  d.findChild<QPushButton*>("button_start_multi_line")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_dot_matrix_char();
  test_dot_matrix_string();
  test_dot_matrix_text();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
