import sys
import os

# --- WARNING SUPPRESSION START ---
import logging
import warnings

# 1. Python Warnings ko ignore karo
warnings.filterwarnings("ignore")

# 2. Transformers Library ki logs ko Error level pe set karo
logging.getLogger("transformers").setLevel(logging.ERROR)

# 3. Tokenizers ki parallelism warning band karo
os.environ["TOKENIZERS_PARALLELISM"] = "false"
# --- WARNING SUPPRESSION END ---

import torch
import math
from transformers import GPT2LMHeadModel, GPT2TokenizerFast

def calculate_perplexity(text):
    model_id = 'gpt2'
    
    # from_pretrained me local_files_only=False rakhein taaki pehli baar download ho sake
    model = GPT2LMHeadModel.from_pretrained(model_id)
    tokenizer = GPT2TokenizerFast.from_pretrained(model_id)

    encodings = tokenizer(text, return_tensors='pt')
    max_length = model.config.n_positions
    stride = 512
    seq_len = encodings.input_ids.size(1)

    nlls = []
    prev_end_loc = 0
    for begin_loc in range(0, seq_len, stride):
        end_loc = min(begin_loc + max_length, seq_len)
        trg_len = end_loc - prev_end_loc
        input_ids = encodings.input_ids[:, begin_loc:end_loc]
        target_ids = input_ids.clone()
        target_ids[:, :-trg_len] = -100

        with torch.no_grad():
            outputs = model(input_ids, labels=target_ids)
            neg_log_likelihood = outputs.loss

        nlls.append(neg_log_likelihood)
        prev_end_loc = end_loc
        if end_loc == seq_len:
            break

    ppl = torch.exp(torch.stack(nlls).mean())
    return ppl.item()

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("0")
        sys.exit()

    file_path = sys.argv[1]
    try:
        # File reading me Error handling
        if not os.path.exists(file_path):
             print("0")
             sys.exit()
             
        with open(file_path, 'r', encoding='utf-8') as f:
            text = f.read()
        
        if len(text) < 10: # Minimum length check
            print("0")
            sys.exit()

        score = calculate_perplexity(text)
        print(f"{score:.2f}")
        
    except Exception as e:
        # Agar koi bhi fatal error aaye toh 0 print karo taaki C++ crash na ho
        print("0")