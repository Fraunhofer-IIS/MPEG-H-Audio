/*-----------------------------------------------------------------------------
Software License for The Fraunhofer FDK MPEG-H Software

Copyright (c) 2018 - 2025 Fraunhofer-Gesellschaft zur Förderung der angewandten
Forschung e.V. and Contributors
All rights reserved.

1. INTRODUCTION

The "Fraunhofer FDK MPEG-H Software" is software that implements the ISO/MPEG
MPEG-H 3D Audio standard for digital audio or related system features. Patent
licenses for necessary patent claims for the Fraunhofer FDK MPEG-H Software
(including those of Fraunhofer), for the use in commercial products and
services, may be obtained from the respective patent owners individually and/or
from Via LA (www.via-la.com).

Fraunhofer supports the development of MPEG-H products and services by offering
additional software, documentation, and technical advice. In addition, it
operates the MPEG-H Trademark Program to ease interoperability testing of end-
products. Please visit www.mpegh.com for more information.

2. COPYRIGHT LICENSE

Redistribution and use in source and binary forms, with or without modification,
are permitted without payment of copyright license fees provided that you
satisfy the following conditions:

* You must retain the complete text of this software license in redistributions
of the Fraunhofer FDK MPEG-H Software or your modifications thereto in source
code form.

* You must retain the complete text of this software license in the
documentation and/or other materials provided with redistributions of
the Fraunhofer FDK MPEG-H Software or your modifications thereto in binary form.
You must make available free of charge copies of the complete source code of
the Fraunhofer FDK MPEG-H Software and your modifications thereto to recipients
of copies in binary form.

* The name of Fraunhofer may not be used to endorse or promote products derived
from the Fraunhofer FDK MPEG-H Software without prior written permission.

* You may not charge copyright license fees for anyone to use, copy or
distribute the Fraunhofer FDK MPEG-H Software or your modifications thereto.

* Your modified versions of the Fraunhofer FDK MPEG-H Software must carry
prominent notices stating that you changed the software and the date of any
change. For modified versions of the Fraunhofer FDK MPEG-H Software, the term
"Fraunhofer FDK MPEG-H Software" must be replaced by the term "Third-Party
Modified Version of the Fraunhofer FDK MPEG-H Software".

3. No PATENT LICENSE

NO EXPRESS OR IMPLIED LICENSES TO ANY PATENT CLAIMS, including without
limitation the patents of Fraunhofer, ARE GRANTED BY THIS SOFTWARE LICENSE.
Fraunhofer provides no warranty of patent non-infringement with respect to this
software. You may use this Fraunhofer FDK MPEG-H Software or modifications
thereto only for purposes that are authorized by appropriate patent licenses.

4. DISCLAIMER

This Fraunhofer FDK MPEG-H Software is provided by Fraunhofer on behalf of the
copyright holders and contributors "AS IS" and WITHOUT ANY EXPRESS OR IMPLIED
WARRANTIES, including but not limited to the implied warranties of
merchantability and fitness for a particular purpose. IN NO EVENT SHALL THE
COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE for any direct, indirect,
incidental, special, exemplary, or consequential damages, including but not
limited to procurement of substitute goods or services; loss of use, data, or
profits, or business interruption, however caused and on any theory of
liability, whether in contract, strict liability, or tort (including
negligence), arising in any way out of the use of this software, even if
advised of the possibility of such damage.

5. CONTACT INFORMATION

Fraunhofer Institute for Integrated Circuits IIS
Attention: Division Audio and Media Technologies - MPEG-H FDK
Am Wolfsmantel 33
91058 Erlangen, Germany
www.iis.fraunhofer.de/amm
amm-info@iis.fraunhofer.de
-----------------------------------------------------------------------------*/

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "libavcodec/avcodec.h"
#include "libavformat/avformat.h"
#include "mpeghdec/mpeghUIManager.h"

#define XML_BUFFER_SIZE 256 * 1024  // 256kB
#define MHAS_BUFFER_SIZE 64 * 1024  // 64kB

static void selectLanguage(HANDLE_MPEGH_UI_MANAGER ui, const char* lang) {
  char buffer[1024];
  sprintf(buffer,
          "<ActionEvent uuid=\"00000000-0000-0000-0000-000000000000\" version=\"11.0\" "
          "actionType=\"70\" paramText=\"%s\" paramInt=\"0\" />",
          lang);

  unsigned flags = 0;
  int err = mpegh_UI_ApplyXmlAction(ui, buffer, strlen(buffer), &flags);
  if (err != MPEGH_UI_OK) {
    printf("Error applying ActionEvent XML to UI Manager: %d\n", err);
  }
}

int main(int argc, char** argv) {
  if (argc != 4) {
    printf("Usage: <program> <channel layout> <input MP4 file> <output PCM file>\n");
    return EXIT_FAILURE;
  }

  const char* layout = argv[1];
  const char* inputFile = argv[2];
  const char* outputFile = argv[3];

  AVFormatContext* input = NULL;
  int ret = avformat_open_input(&input, inputFile, NULL, NULL);
  if (ret < 0) {
    printf("Failed to open input file: %s\n", av_err2str(ret));
    return EXIT_FAILURE;
  }
  if (input->iformat) {
    printf("Detected input format: %s\n", input->iformat->name);
  }

  FILE* output = fopen(outputFile, "wb");

  AVStream* stream = NULL;
  for (unsigned i = 0; i < input->nb_streams; ++i) {
    if (input->streams && input->streams[i] && input->streams[i]->codecpar &&
        input->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
      stream = input->streams[i];
      printf("Using audio stream: %u: %s\n", i, avcodec_get_name(stream->codecpar->codec_id));
      break;
    }
  }

  if (!stream) {
    printf("No supported audio stream found!\n");
    avformat_close_input(&input);
    fclose(output);
    return EXIT_FAILURE;
  }

  const AVCodec* codec = avcodec_find_decoder(stream->codecpar->codec_id);
  if (!codec) {
    printf("Failed to find a matching decoder for selected audio codec: %s\n",
           avcodec_get_name(stream->codecpar->codec_id));
    avformat_close_input(&input);
    fclose(output);
    return EXIT_FAILURE;
  }

  AVCodecContext* decoder = avcodec_alloc_context3(codec);
  if (!decoder) {
    printf("Failed to allocate decoder!\n");
    avformat_close_input(&input);
    fclose(output);
    return EXIT_FAILURE;
  }

  AVDictionary* options = NULL;
  if ((ret = av_dict_set(&options, "ch_layout", layout, 0)) < 0) {
    printf("Failed to allocate the decoder options: %s\n", av_err2str(ret));
    avformat_close_input(&input);
    fclose(output);
    return EXIT_FAILURE;
  }

  if ((ret = avcodec_open2(decoder, codec, &options)) < 0) {
    printf("Failed to open the %s decoder: %s\n", avcodec_get_name(stream->codecpar->codec_id),
           av_err2str(ret));
    avformat_close_input(&input);
    fclose(output);
    return EXIT_FAILURE;
  }

  HANDLE_MPEGH_UI_MANAGER ui = mpegh_UI_Manager_Open();
  if (!ui) {
    printf("Failed to open MPEG-H UI Manager instance!\n");
    avformat_close_input(&input);
    fclose(output);
    avcodec_free_context(&decoder);
    return EXIT_FAILURE;
  }

  AVPacket* packet = av_packet_alloc();
  AVFrame* frame = av_frame_alloc();
  AVBufferRef* mhas = av_buffer_alloc(MHAS_BUFFER_SIZE);
  while ((ret = av_read_frame(input, packet)) != AVERROR_EOF) {
    if (ret < 0) {
      printf("Error reading next input packet, aborting: %s\n", av_err2str(ret));
      break;
    } else if (packet->stream_index != stream->index) {
      // Ignore packet
      av_packet_unref(packet);
      continue;
    }
    if (packet->time_base.num == 0) {
      packet->time_base = stream->time_base;
    }
    printf("Read input frame: %ld/%d (%ld/%d)\n", packet->pts * packet->time_base.num,
           packet->time_base.den, packet->duration * packet->time_base.num, packet->time_base.den);

    ////
    // MPEG-H UI Manager insertion
    ////
    {
      int err = mpegh_UI_FeedMHAS(ui, packet->data, packet->size);
      if (err != MPEGH_UI_OK) {
        printf("Error feeding MHAS to UI Manager, aborting: %d\n", err);
        av_packet_unref(packet);
        break;
      }

      // Test-wise "interactivity"
      if (packet->pts >= 150000 && packet->pts < 151000) {
        printf("Applying ActionEvent XML...\n");
        selectLanguage(ui, "eng");
      }

      char xml[XML_BUFFER_SIZE];
      unsigned flags = 0;
      if ((err = mpegh_UI_GetXmlSceneState(ui, xml, XML_BUFFER_SIZE, 0, &flags)) != MPEGH_UI_OK) {
        printf("Error reading AudioScene from UI Manager, aborting: %d\n", err);
        av_packet_unref(packet);
        break;
      } else if (flags != MPEGH_UI_NO_CHANGE) {
        printf("UI Manager AudioScene changed: %s\n", xml);
      }

      unsigned bufferSize = packet->size;
      memcpy(mhas->data, packet->data, packet->size);
      if ((err = mpegh_UI_UpdateMHAS(ui, mhas->data, mhas->size, &bufferSize)) != MPEGH_UI_OK) {
        printf("Error updating MHAS in UI Manager, aborting: %d\n", err);
        av_packet_unref(packet);
        av_free(mhas);
        break;
      } else if (bufferSize != packet->size) {
        printf("UI Manager modified MHAS buffer (%d -> %u)...\n", packet->size, bufferSize);
        packet->size = bufferSize;
        packet->data = mhas->data;
        av_buffer_replace(&packet->buf, mhas);
      }
    }

    if ((ret = avcodec_send_packet(decoder, packet)) < 0) {
      printf("Error feeding packet to decoder, aborting: %s\n", av_err2str(ret));
      av_packet_unref(packet);
      break;
    }
    av_packet_unref(packet);

    if ((ret = avcodec_receive_frame(decoder, frame)) < 0) {
      if (ret == AVERROR(EAGAIN)) {
        printf("No output frame available yet...\n");
        continue;
      } else if (ret == AVERROR_EOF) {
        printf("Decoding finished!\n");
        continue;
      } else {
        printf("Error reading frame from, aborting: %s\n", av_err2str(ret));
        break;
      }
    }

    printf("Decoded output frame: %ld/%d (%ld/%d)\n", frame->pts * frame->time_base.num,
           frame->time_base.den, frame->duration * frame->time_base.num, frame->time_base.den);
    if (output) {
      fwrite(frame->buf[0]->data, 1, frame->buf[0]->size, output);
    }
  }
  printf("End of input file reached!\n");
  av_buffer_unref(&mhas);

  // Flush the decoder
  if ((ret = avcodec_send_packet(decoder, NULL)) < 0) {
    printf("Error feeding packet to decoder, aborting: %s\n", av_err2str(ret));
  } else {
    while ((ret = avcodec_receive_frame(decoder, frame)) != AVERROR_EOF) {
      if (ret < 0) {
        printf("Error reading frame from, aborting: %s\n", av_err2str(ret));
        break;
      }
      printf("Decoded output frame: %ld/%d (%ld/%d)\n", frame->pts * frame->time_base.num,
             frame->time_base.den, frame->duration * frame->time_base.num, frame->time_base.den);
      if (output) {
        fwrite(frame->buf[0]->data, 1, frame->buf[0]->size, output);
      }
    }
    if (ret == AVERROR_EOF) {
      printf("Decoding finished!\n");
    }
  }

  av_frame_free(&frame);
  av_packet_free(&packet);
  avcodec_free_context(&decoder);
  fflush(output);
  fclose(output);
  avformat_close_input(&input);
  mpegh_UI_Manager_Close(ui);
  return EXIT_SUCCESS;
}
