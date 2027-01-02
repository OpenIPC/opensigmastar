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
// Modified: only the search part of the decoder is left, the model runs outside


#include "decoder/asr_decoder.h"

#include <utility>

namespace wenet {

AsrDecoder::AsrDecoder(std::shared_ptr<DecodeResource> resource,
                       const DecodeOptions& opts)
    : post_processor_(resource->post_processor),
      fst_(resource->fst),
      symbol_table_(resource->symbol_table),
      unit_table_(resource->unit_table),
      opts_(opts) {
  if (nullptr == fst_) {
    searcher_.reset(new CtcPrefixBeamSearch(opts.ctc_prefix_search_opts,
                                            resource->context_graph));
  } else {
    searcher_.reset(new CtcWfstBeamSearch(*fst_, opts.ctc_wfst_search_opts,
                                          resource->context_graph));
  }
}

void AsrDecoder::Reset() {
  start_ = false;
  result_.clear();
  num_frames_ = 0;
  global_frame_offset_ = 0;
  searcher_->Reset();
}

DecodeState AsrDecoder::WfstDecode(
    std::vector<std::vector<float>>& ctc_log_probs) {
  return this->WfstDecoding(ctc_log_probs);
}

DecodeState AsrDecoder::WfstDecoding(
    std::vector<std::vector<float>>& ctc_log_probs) {
  DecodeState state = DecodeState::kEndFeats;
  searcher_->Search(ctc_log_probs);
  UpdateResult();
  start_ = true;
  return state;
}

void AsrDecoder::Rescoring() {
  searcher_->FinalizeSearch();
  UpdateResult(true);
}

void AsrDecoder::UpdateResult(bool finish) {
  const auto& hypotheses = searcher_->Outputs();
  const auto& inputs = searcher_->Inputs();
  const auto& likelihood = searcher_->Likelihood();
  const auto& times = searcher_->Times();
  result_.clear();

  CHECK_EQ(hypotheses.size(), likelihood.size());
  for (size_t i = 0; i < hypotheses.size(); i++) {
    const std::vector<int>& hypothesis = hypotheses[i];

    DecodeResult path;
    path.score = likelihood[i];
    for (size_t j = 0; j < hypothesis.size(); j++) {
      std::string word = symbol_table_->Find(hypothesis[j]);
      // A detailed explanation of this if-else branch can be found in
      // https://github.com/wenet-e2e/wenet/issues/583#issuecomment-907994058
      if (searcher_->Type() == kWfstBeamSearch) {
        path.sentence += (' ' + word);
      } else {
        path.sentence += (word);
      }
    }

    if (post_processor_ != nullptr) {
      path.sentence = post_processor_->Process(path.sentence, finish);
    }
    result_.emplace_back(path);
  }
}

}  // namespace wenet
