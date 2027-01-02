// Copyright (c) 2020 Mobvoi Inc (Binbin Zhang, Di Wu)
//               2022 Binbin Zhang (binbzha@qq.com)
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
// Modified: fixed options in place of flags, no model, no unit table, no context


#ifndef DECODER_PARAMS_H_
#define DECODER_PARAMS_H_

#include <memory>
#include <string>
#include <utility>

#include "decoder/asr_decoder.h"
#include "post_processor/post_processor.h"

namespace wenet {

std::shared_ptr<DecodeOptions> InitDecodeOptionsFromFlags() {
  auto decode_config = std::make_shared<DecodeOptions>();
  decode_config->chunk_size = -1;
  decode_config->num_left_chunks = -1;
  decode_config->ctc_weight = 1.0;
  decode_config->rescoring_weight = 0.0;
  decode_config->reverse_weight = 0.0;
  decode_config->ctc_wfst_search_opts.max_active = 7000;
  decode_config->ctc_wfst_search_opts.min_active = 200;
  decode_config->ctc_wfst_search_opts.beam = 15.0;
  decode_config->ctc_wfst_search_opts.lattice_beam = 7.5;
  decode_config->ctc_wfst_search_opts.acoustic_scale = 1.0;
  decode_config->ctc_wfst_search_opts.blank_skip_thresh = 0.98;
  decode_config->ctc_wfst_search_opts.length_penalty = 0.0;
  decode_config->ctc_wfst_search_opts.nbest = 10;
  decode_config->ctc_prefix_search_opts.first_beam_size = 10;
  decode_config->ctc_prefix_search_opts.second_beam_size = 10;
  return decode_config;
}

std::shared_ptr<DecodeResource> InitDecodeResourceFromFlags(
    std::string fst_path, std::string dict_path) {
  auto resource = std::make_shared<DecodeResource>();

  std::shared_ptr<fst::Fst<fst::StdArc>> fst = nullptr;
  if (!fst_path.empty()) {
    fst.reset(fst::Fst<fst::StdArc>::Read(fst_path));
    CHECK(fst != nullptr);
  }
  resource->fst = fst;

  auto symbol_table = std::shared_ptr<fst::SymbolTable>(
      fst::SymbolTable::ReadText(dict_path));
  resource->symbol_table = symbol_table;
  std::shared_ptr<fst::SymbolTable> unit_table = nullptr;
  resource->unit_table = unit_table;

  PostProcessOptions post_process_opts;
  resource->post_processor =
      std::make_shared<PostProcessor>(std::move(post_process_opts));
  return resource;
}

}  // namespace wenet

#endif  // DECODER_PARAMS_H_
