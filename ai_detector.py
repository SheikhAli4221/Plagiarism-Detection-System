import sys
import os
import logging
import warnings

# --- WARNING SUPPRESSION ---
warnings.filterwarnings("ignore")
logging.getLogger("transformers").setLevel(logging.ERROR)
os.environ["TOKENIZERS_PARALLELISM"] = "false"

# --- IMPORTS ---
import torch
import math
from transformers import GPT2LMHeadModel, GPT2TokenizerFast
# Add imports for PDF/DOCX reading
from PyPDF2 import PdfReader
from docx import Document

# --- HELPER: EXTRACT TEXT FROM FILES ---
def get_text_from_file(file_path):
    ext = os.path.splitext(file_path)[1].lower()
    text = ""
    try:
        if ext == '.pdf':
            reader = PdfReader(file_path)
            for page in reader.pages:
                extracted = page.extract_text()
                if extracted: text += extracted + " "
        
        elif ext == '.docx':
            doc = Document(file_path)
            for para in doc.paragraphs:
                text += para.text + " "
        
        else: # Assume .txt
            with open(file_path, 'r', encoding='utf-8', errors='ignore') as f:
                text = f.read()
    except Exception:
        return ""
    return text

# --- CORE: CALCULATE PERPLEXITY ---
def calculate_perplexity(text):
    model_id = 'gpt2'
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

    if not nlls: return 0.0
    ppl = torch.exp(torch.stack(nlls).mean())
    return ppl.item()

# --- MAIN ---
if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("0")
        sys.exit()

    file_path = sys.argv[1]
    
    # 1. Use the new function to handle PDF/DOCX
    text_content = get_text_from_file(file_path)

    # 2. Validation
    if len(text_content.strip()) < 10: 
        print("0") # Text too short or failed to read
        sys.exit()

    # 3. Calculate
    try:
        score = calculate_perplexity(text_content)
        print(f"{score:.2f}")
    except Exception:
        print("0")