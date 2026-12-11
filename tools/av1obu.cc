/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 *
 * An AV1 OBU Parser. It accepts 2x input formats:
 * (1) IVF files (detected by the "DKIF" signature, or forced with --ivf).
 * (2) Low-overhead bitstream format files (Section 5.2 of the AV1 spec,
 *   e.g. the output of "ffmpeg -f obu", an MP4 sample, or the av1C
 *   configOBUs), forced with --obu.
 * It dumps the contents of each OBU read.
 */

#if defined WIN32 || defined _WIN32 || defined __CYGWIN__
#include "ya_getopt.h"
#else
#include <getopt.h>
#endif
#include <stdio.h>
#include <stdlib.h>

#include <cinttypes>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "av1_bitstream_parser.h"
#include "av1_bitstream_parser_state.h"
#include "av1_common.h"
#include "av1_configuration_box_parser.h"
#include "av1_ivf_parser.h"
#include "av1_obu_parser.h"
#include "av1_utils.h"
#include "config.h"

extern int optind;

// exit codes: tell a bitstream we do not support from a broken one
constexpr int kExitOk = 0;
constexpr int kExitInvalidBitstream = 1;
constexpr int kExitUnimplemented = 2;

enum Dumpmode { dump_all, dump_length };
enum Inputformat { input_auto, input_ivf, input_obu };

typedef struct arg_options {
  int debug;
  Dumpmode dumpmode;
  Inputformat inputformat;
  bool as_one_line;
  bool add_offset;
  bool add_length;
  bool add_parsed_length;
  char* av1c_file;
  char* infile;
  char* outfile;
} arg_options;

// default option values
arg_options DEFAULT_OPTIONS{
    .debug = 0,
    .dumpmode = dump_all,
    .inputformat = input_auto,
    .as_one_line = true,
    .add_offset = false,
    .add_length = false,
    .add_parsed_length = false,
    .av1c_file = nullptr,
    .infile = nullptr,
    .outfile = nullptr,
};

void usage(char* name) {
  fprintf(stderr, "usage: %s [options] [<infile>]\n", name);
  fprintf(stderr, "where options are:\n");
  fprintf(stderr, "\t-d:\t\tIncrease debug verbosity [default: %i]\n",
          DEFAULT_OPTIONS.debug);
  fprintf(stderr, "\t-q:\t\tZero debug verbosity\n");
  fprintf(stderr, "\t-i <infile>:\t\tAV1 file to parse [default: stdin]\n");
  fprintf(stderr, "\t-o <output>:\t\tAV1 parsing output [default: stdout]\n");
  fprintf(stderr,
          "\t--av1c-file <infile>:\t\tav1C payload (no box header) to parse "
          "bitstream state from [default: none]\n");
  fprintf(stderr, "\t--ivf:\t\tInput is an IVF file\n");
  fprintf(stderr,
          "\t--obu:\t\tInput is a low-overhead bitstream format (OBU) "
          "file\n");
  fprintf(stderr,
          "\t--auto:\t\tDetect the input format (IVF if it starts with "
          "\"DKIF\", OBU otherwise) [default]\n");
  fprintf(stderr, "\t--dump-all\t\tDump all the parsed contents [default]\n");
  fprintf(stderr, "\t--dump-length\t\tDump one CSV line per OBU\n");
  fprintf(stderr, "\t--as-one-line:\tSet as_one_line flag%s\n",
          DEFAULT_OPTIONS.as_one_line ? " [default]" : "");
  fprintf(stderr, "\t--no-as-one-line:\tReset as_one_line flag%s\n",
          !DEFAULT_OPTIONS.as_one_line ? " [default]" : "");
  fprintf(stderr, "\t--add-offset:\tSet add_offset flag%s\n",
          DEFAULT_OPTIONS.add_offset ? " [default]" : "");
  fprintf(stderr, "\t--no-add-offset:\tReset add_offset flag%s\n",
          !DEFAULT_OPTIONS.add_offset ? " [default]" : "");
  fprintf(stderr, "\t--add-length:\tSet add_length flag%s\n",
          DEFAULT_OPTIONS.add_length ? " [default]" : "");
  fprintf(stderr, "\t--no-add-length:\tReset add_length flag%s\n",
          !DEFAULT_OPTIONS.add_length ? " [default]" : "");
  fprintf(stderr, "\t--add-parsed-length:\tSet add_parsed_length flag%s\n",
          DEFAULT_OPTIONS.add_parsed_length ? " [default]" : "");
  fprintf(stderr, "\t--no-add-parsed-length:\tReset add_parsed_length flag%s\n",
          !DEFAULT_OPTIONS.add_parsed_length ? " [default]" : "");
  fprintf(stderr, "\t--version:\t\tDump version number\n");
  fprintf(stderr, "\t-h:\t\tHelp\n");
  exit(-1);
}

// long options with no equivalent short option
enum {
  QUIET_OPTION = CHAR_MAX + 1,
  IVF_OPTION,
  OBU_OPTION,
  AUTO_OPTION,
  DUMP_ALL_OPTION,
  DUMP_LENGTH_OPTION,
  AS_ONE_LINE_FLAG_OPTION,
  NO_AS_ONE_LINE_FLAG_OPTION,
  ADD_OFFSET_FLAG_OPTION,
  NO_ADD_OFFSET_FLAG_OPTION,
  ADD_LENGTH_FLAG_OPTION,
  NO_ADD_LENGTH_FLAG_OPTION,
  ADD_PARSED_LENGTH_FLAG_OPTION,
  NO_ADD_PARSED_LENGTH_FLAG_OPTION,
  AV1C_FILE_OPTION,
  VERSION_OPTION,
  HELP_OPTION
};

int parse_args(int argc, char** argv, arg_options* options) {
  int c;

  // set default options
  *options = DEFAULT_OPTIONS;

  // getopt_long stores the option index here
  int optindex = 0;

  // long options
  static struct option longopts[] = {
      // matching options to short options
      {"debug", no_argument, NULL, 'd'},
      {"infile", required_argument, NULL, 'i'},
      {"outfile", required_argument, NULL, 'o'},
      // options without a short option
      {"quiet", no_argument, NULL, QUIET_OPTION},
      {"ivf", no_argument, NULL, IVF_OPTION},
      {"obu", no_argument, NULL, OBU_OPTION},
      {"auto", no_argument, NULL, AUTO_OPTION},
      {"dump-all", no_argument, NULL, DUMP_ALL_OPTION},
      {"dump-length", no_argument, NULL, DUMP_LENGTH_OPTION},
      {"as-one-line", no_argument, NULL, AS_ONE_LINE_FLAG_OPTION},
      {"no-as-one-line", no_argument, NULL, NO_AS_ONE_LINE_FLAG_OPTION},
      {"add-offset", no_argument, NULL, ADD_OFFSET_FLAG_OPTION},
      {"no-add-offset", no_argument, NULL, NO_ADD_OFFSET_FLAG_OPTION},
      {"add-length", no_argument, NULL, ADD_LENGTH_FLAG_OPTION},
      {"no-add-length", no_argument, NULL, NO_ADD_LENGTH_FLAG_OPTION},
      {"add-parsed-length", no_argument, NULL, ADD_PARSED_LENGTH_FLAG_OPTION},
      {"no-add-parsed-length", no_argument, NULL,
       NO_ADD_PARSED_LENGTH_FLAG_OPTION},
      {"av1c-file", required_argument, NULL, AV1C_FILE_OPTION},
      {"version", no_argument, NULL, VERSION_OPTION},
      {"help", no_argument, NULL, HELP_OPTION},
      {NULL, 0, NULL, 0}};

  // parse arguments
  while ((c = getopt_long(argc, argv, "dqi:o:h", longopts, &optindex)) != -1) {
    switch (c) {
      case 'd':
        options->debug += 1;
        break;
      case 'q':
      case QUIET_OPTION:
        options->debug = 0;
        break;
      case 'i':
        options->infile = optarg;
        break;
      case 'o':
        options->outfile = optarg;
        break;
      case IVF_OPTION:
        options->inputformat = input_ivf;
        break;
      case OBU_OPTION:
        options->inputformat = input_obu;
        break;
      case AUTO_OPTION:
        options->inputformat = input_auto;
        break;
      case DUMP_ALL_OPTION:
        options->dumpmode = dump_all;
        break;
      case DUMP_LENGTH_OPTION:
        options->dumpmode = dump_length;
        break;
      case AS_ONE_LINE_FLAG_OPTION:
        options->as_one_line = true;
        break;
      case NO_AS_ONE_LINE_FLAG_OPTION:
        options->as_one_line = false;
        break;
      case ADD_OFFSET_FLAG_OPTION:
        options->add_offset = true;
        break;
      case NO_ADD_OFFSET_FLAG_OPTION:
        options->add_offset = false;
        break;
      case ADD_LENGTH_FLAG_OPTION:
        options->add_length = true;
        break;
      case NO_ADD_LENGTH_FLAG_OPTION:
        options->add_length = false;
        break;
      case ADD_PARSED_LENGTH_FLAG_OPTION:
        options->add_parsed_length = true;
        break;
      case NO_ADD_PARSED_LENGTH_FLAG_OPTION:
        options->add_parsed_length = false;
        break;
      case AV1C_FILE_OPTION:
        options->av1c_file = optarg;
        break;
      case VERSION_OPTION:
        fprintf(stdout, "version: %s\n", PROJECT_VERSION);
        exit(0);
      case 'h':
      case HELP_OPTION:
      default:
        usage(argv[0]);
    }
  }

  // a trailing argument is the input file
  if (optind < argc) {
    if (options->infile != nullptr || optind + 1 < argc) {
      fprintf(stderr, "error: too many input files\n");
      return -1;
    }
    options->infile = argv[optind];
  }

  return 0;
}

#ifdef FDUMP_DEFINE
namespace {
// dump one OBU as a CSV line
void dump_obu_csv(FILE* outfp, int obu_num, int frame_num,
                  const av1obu::Av1ObuParser::ObuState& obu) {
  uint32_t obu_type = obu.obu_header->obu_type;
  std::string frame_type = "";
  std::string show_existing_frame = "";
  std::string show_frame = "";
  std::string frame_width = "";
  std::string frame_height = "";
  std::string refresh_frame_flags = "";
  if (obu.frame_header != nullptr) {
    const auto& frame_header = *obu.frame_header;
    show_existing_frame = std::to_string(frame_header.show_existing_frame);
    if (frame_header.IsFrameTypeKnown()) {
      frame_type = av1obu::FrameTypeToString(frame_header.frame_type);
      show_frame = std::to_string(frame_header.show_frame);
      // the frame size after superres (UpscaledWidth x FrameHeight)
      frame_width = std::to_string(frame_header.UpscaledWidth);
      frame_height = std::to_string(frame_header.FrameHeight);
      refresh_frame_flags = std::to_string(frame_header.refresh_frame_flags);
    }
  }
  fprintf(outfp, "%i,%i,%zu,%" PRIu32 ",%s,%zu,%s,%s,%s,%s,%s,%s\n", obu_num,
          frame_num, obu.offset, obu_type,
          av1obu::ObuTypeToString(obu_type).c_str(), obu.length,
          frame_type.c_str(), show_existing_frame.c_str(), show_frame.c_str(),
          frame_width.c_str(), frame_height.c_str(),
          refresh_frame_flags.c_str());
}
}  // namespace
#endif  // FDUMP_DEFINE

int main(int argc, char** argv) {
  arg_options options;

  // parse args
  if (parse_args(argc, argv, &options) != 0) {
    usage(argv[0]);
    exit(-1);
  }

  // print args
  if (options.debug > 1) {
    printf("options.debug = %i\n", options.debug);
    printf("options.infile = %s\n",
           (options.infile == nullptr) ? "null" : options.infile);
    printf("options.outfile = %s\n",
           (options.outfile == nullptr) ? "null" : options.outfile);
  }

  // 1. prepare bitstream parsing
  av1obu::ParsingOptions parsing_options;
  parsing_options.add_offset = options.add_offset;
  parsing_options.add_length = options.add_length;
  parsing_options.add_parsed_length = options.add_parsed_length;

  av1obu::reset_unimplemented_count();
  av1obu::Av1BitstreamParserState bitstream_parser_state;

  // 2. parse the av1C (if any): its sequence header goes into the
  // bitstream parser state
  std::unique_ptr<av1obu::Av1ConfigurationBoxParser::ConfigurationBoxState>
      configuration_box;
  if (options.av1c_file != nullptr) {
    std::vector<uint8_t> av1c_buffer;
    if (av1obu::Av1Utils::ReadFile(options.av1c_file, av1c_buffer) < 0) {
      return -1;
    }
    configuration_box =
        av1obu::Av1ConfigurationBoxParser::ParseConfigurationBox(
            av1c_buffer.data(), av1c_buffer.size(), &bitstream_parser_state,
            parsing_options);
    if (configuration_box == nullptr) {
      fprintf(stderr, "error: cannot parse av1C file\n");
      return kExitInvalidBitstream;
    }
  }

  // 3. read infile into buffer
  std::vector<uint8_t> buffer;
  if (av1obu::Av1Utils::ReadFile(options.infile, buffer) < 0) {
    return -1;
  }

  // 4. parse buffer
  bool is_ivf = (options.inputformat == input_ivf) ||
                (options.inputformat == input_auto &&
                 av1obu::Av1IvfParser::IsIvf(buffer.data(), buffer.size()));
  std::unique_ptr<av1obu::Av1BitstreamParser::IvfBitstreamState> ivf_bitstream;
  // the list of temporal units (one per IVF frame, or a single one)
  std::vector<const av1obu::Av1BitstreamParser::BitstreamState*> bitstreams;
  std::unique_ptr<av1obu::Av1BitstreamParser::BitstreamState> bitstream;
  if (is_ivf) {
    ivf_bitstream = av1obu::Av1BitstreamParser::ParseIvfBitstream(
        buffer.data(), buffer.size(), &bitstream_parser_state, parsing_options);
    if (ivf_bitstream == nullptr) {
      fprintf(stderr, "error: cannot parse IVF file\n");
      return kExitInvalidBitstream;
    }
    for (const auto& frame : ivf_bitstream->frames) {
      bitstreams.push_back(frame.get());
    }
  } else {
    bitstream = av1obu::Av1BitstreamParser::ParseBitstream(
        buffer.data(), buffer.size(), &bitstream_parser_state, parsing_options);
    bitstreams.push_back(bitstream.get());
  }

#ifdef FDUMP_DEFINE
  // 5. dump parsed output

  // 5.1. get outfile file descriptor
  FILE* outfp;
  bool must_close_fp = false;
  if (options.outfile == nullptr ||
      (strlen(options.outfile) == 1 && options.outfile[0] == '-')) {
    // use stdout
    outfp = stdout;
  } else {
    must_close_fp = true;
    outfp = fopen(options.outfile, "wb");
    if (outfp == nullptr) {
      // did not work
      fprintf(stderr, "Could not open output file: \"%s\"\n", options.outfile);
      return -1;
    }
  }

  int indent_level = (options.as_one_line) ? -1 : 0;
  if (configuration_box != nullptr && options.dumpmode == dump_all) {
    configuration_box->fdump(outfp, indent_level, parsing_options);
    fprintf(outfp, "\n");
  }
  if (options.dumpmode == dump_length) {
    // add a CSV header
    fprintf(outfp,
            "obu_num,frame_num,offset,obu_type,obu_type_str,obu_length_bytes,"
            "frame_type,show_existing_frame,show_frame,frame_width,"
            "frame_height,refresh_frame_flags\n");
  } else if (ivf_bitstream != nullptr) {
    ivf_bitstream->ivf->fdump(outfp, indent_level);
    fprintf(outfp, "\n");
  }

  // 5.2. dump the contents of each OBU
  int obu_num = 0;
  int frame_num = 0;
  for (const auto* tu : bitstreams) {
    if (options.dumpmode == dump_all && ivf_bitstream != nullptr) {
      const auto& frame =
          ivf_bitstream->ivf->frames[static_cast<size_t>(frame_num)];
      fprintf(outfp,
              "frame { frame_num: %i pts: %" PRIu64 " size: %" PRIu32 " }\n",
              frame_num, frame.pts, frame.frame_size);
    }
    for (const auto& obu : tu->obus) {
      if (options.dumpmode == dump_all) {
        obu->fdump(outfp, indent_level, parsing_options);
        fprintf(outfp, "\n");
      } else {
        dump_obu_csv(outfp, obu_num, frame_num, *obu);
      }
      obu_num += 1;
    }
    frame_num += 1;
  }

  // clean-up FD
  if (must_close_fp) {
    fclose(outfp);
  }
#endif  // FDUMP_DEFINE

  // 6. report how the parse went
  //   kExitOk: every OBU parsed
  //   kExitInvalidBitstream: at least one OBU did not parse
  //   kExitUnimplemented: the bitstream needs syntax we do not support yet
  size_t unparsed_obus = 0;
  size_t unparsed_bytes = 0;
  for (const auto* tu : bitstreams) {
    unparsed_bytes += tu->unparsed_length;
    for (const auto& obu : tu->obus) {
      if (!obu->payload_parsed) {
        unparsed_obus += 1;
      }
    }
  }
  uint32_t unimplemented = av1obu::get_unimplemented_count();
  if (unimplemented > 0) {
    fprintf(stderr,
            "error: bitstream uses %" PRIu32
            " unimplemented syntax structure(s)\n",
            unimplemented);
    return kExitUnimplemented;
  }
  if (unparsed_obus > 0 || unparsed_bytes > 0) {
    fprintf(stderr, "error: %zu OBU(s) left unparsed, %zu trailing bytes\n",
            unparsed_obus, unparsed_bytes);
    return kExitInvalidBitstream;
  }
  return kExitOk;
}
