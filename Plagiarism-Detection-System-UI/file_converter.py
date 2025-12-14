import sys
import os
from PyPDF2 import PdfReader
from docx import Document

def extract_text(file_path):
    ext = os.path.splitext(file_path)[1].lower()
    text = ""
    try:
        if ext == '.pdf':
            reader = PdfReader(file_path)
            for page in reader.pages:
                t = page.extract_text()
                if t: text += t + " "
        
        elif ext == '.docx':
            doc = Document(file_path)
            for para in doc.paragraphs:
                text += para.text + " "
        
        elif ext == '.txt':
            with open(file_path, 'r', encoding='utf-8', errors='ignore') as f:
                text = f.read()
                
    except Exception as e:
        return "" # Return empty if failed
        
    return text

if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit()

    input_path = sys.argv[1]
    
    # Extract text
    content = extract_text(input_path)
    
    # Write to a temp file that C++ can read
    # We use 'utf-8' to handle emojis or special chars
    with open("temp_read.txt", "w", encoding="utf-8") as f:
        f.write(content)