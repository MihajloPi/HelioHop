#ifndef HELIOHOP_SHELL_TERMINAL_H_
#define HELIOHOP_SHELL_TERMINAL_H_

#include <string>

namespace shell {

// Prepares the terminal for colours and UTF-8, and puts it back at the end.
class Terminal {
 public:
  Terminal();
  ~Terminal();
  Terminal(const Terminal&) = delete;
  Terminal& operator=(const Terminal&) = delete;

  // A person reads the output, not a file or another program.
  bool interactive() const { return output_; }
  // A person types the commands.
  bool typed() const { return input_; }
  int Columns() const;

  bool colors() const { return colors_; }
  void set_colors(bool colors) { colors_ = colors; }

  // Returns text on a background, as 0xRRGGBB. Without colours, only the text.
  std::string On(unsigned rgb, const std::string& text) const;
  std::string Bold(const std::string& text) const;
  std::string Dim(const std::string& text) const;

 private:
  bool input_ = false;
  bool output_ = false;
  bool colors_ = false;
  unsigned old_mode_ = 0;
  unsigned old_page_ = 0;
};

}  // namespace shell

#endif  // HELIOHOP_SHELL_TERMINAL_H_
