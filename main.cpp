#include <iostream>
#include <windows.h>
#include <commdlg.h>
#include <string>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <regex>
using namespace std;
class FileSelector {
public:
    string selectFile() {
        char filename[MAX_PATH];
        OPENFILENAMEA ofn;
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = NULL;
        ofn.lpstrFile = filename;
        ofn.lpstrFile[0] = '\0';
        ofn.nMaxFile = sizeof(filename);
        ofn.lpstrFilter = "Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrFileTitle = NULL;
        ofn.nMaxFileTitle = 0;
        ofn.lpstrInitialDir = NULL;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        cout << "Opening File Explorer..." << endl;
        if (GetOpenFileNameA(&ofn)) {
            return string(ofn.lpstrFile);
        } else {
            return "";
        }
    }
};
class FileHandler {
public:
    // Function to read file content based on path
    string readFile(string filePath) {
        ifstream file(filePath);
        string content = "";
        string line;
        if (!file.is_open()) {
            cerr << "[Error] Could not open file: " << filePath << endl;
            return "";
        }
        // Read the file line by line
        while (getline(file, line)) {
            content += line + " "; // Add space to preserve sentence separation
        }
        file.close();
        return content;
    }
};
struct Node {
    string sentence;
    Node* next;

    Node(string val) {
        sentence = val;
        next = nullptr;
    }
};
class LinkedList {
public:
    Node* head;
    LinkedList() {
        head = nullptr;
    }
    void addSentence(string text) {
        // Basic cleaning: Skip empty strings or strings with just spaces
        if (text.length() < 2) return; 
        // Trim leading spaces
        size_t first = text.find_first_not_of(" ");
        if (string::npos == first) return;
        string cleanedText = text.substr(first);
        Node* newNode = new Node(cleanedText);
        if (head == nullptr) {
            head = newNode;
        } else {
            Node* temp = head;
            while (temp->next != nullptr) {
                temp = temp->next;
            }
            temp->next = newNode;
        }
    }
    void displayList() {
        Node* temp = head;
        int count = 1;
        while (temp != nullptr) {
            cout << "Sentence " << count << ": " << temp->sentence << endl;
            temp = temp->next;
            count++;
        }
    }
};
string cleanText(string rawText) {
    string cleaned = "";
    for (char c : rawText) {
        //Check if character is a punctuation mark
        if (ispunct(c)) {
            // Replace punctuation with a space to prevent words joining
            cleaned += ' '; 
        } 
        else {
            //Convert to lowercase and append
            cleaned += tolower(c);
        }
    }
    //Remove double spaces created by punctuation removal (Basic logic)
    string finalString = "";
    bool spaceFound = false;
    for(char c : cleaned) {
        if(c == ' ') {
            if(!spaceFound) {
                finalString += c;
                spaceFound = true;
            }
        } else {
            finalString += c;
            spaceFound = false;
        }
    }
    return finalString;
}
void tokenizeAndStore(string content, LinkedList& list) {
    // Define the Regex Pattern: Split by '.', '?', or '!'
    // The pattern "[.!?]+" means "one or more occurrences of these punctuation marks"
    regex re("[.!?]+");
    // Use sregex_token_iterator to split the string
    // The '-1' argument tells it to keep the text BETWEEN the delimiters
    sregex_token_iterator it(content.begin(), content.end(), re, -1);
    sregex_token_iterator end;

    for (; it != end; ++it) {
        string token = it->str();
        // Add valid sentences to the list
        if (!token.empty()) {
            //we clean the sentence specifically
            string cleanToken = cleanText(token);
            //Add the clean sentence to the list
            list.addSentence(cleanToken);
        }
    }
}
int main() {
    FileSelector selector;
    FileHandler fileManager;
    LinkedList doc1List;
    LinkedList doc2List;
    string filePath1, filePath2;
    cout << "--- Plagiarism Detection System ---" << endl;
    cout << "\n[Action] Please select Document 1 from the popup window..." << endl;
    filePath1 = selector.selectFile();
    if (filePath1.empty()) {
        cout << "Error: No file selected for Document 1. Exiting." << endl;
        return 0;
    }
    cout << "Selected: " << filePath1 << endl;
    cout << "\n[Action] Please select Document 2 from the popup window..." << endl;
    filePath2 = selector.selectFile();
    if (filePath2.empty()) {
        cout << "Error: No file selected for Document 2. Exiting." << endl;
        return 0;
    }
    cout << "Selected: " << filePath2 << endl;
    cout << "\n[Step 1] Reading Files..." << endl;
    string rawText1 = fileManager.readFile(filePath1);
    string rawText2 = fileManager.readFile(filePath2);
    cout << "[Step 2] Processing Text (Tokenizing & Cleaning)..." << endl;
    tokenizeAndStore(rawText1, doc1List); 
    tokenizeAndStore(rawText2, doc2List);
    // --- DEBUG OUTPUT ---
    cout << "\n--- Document 1 Structure ---" << endl;
    doc1List.displayList();
    cout << "\n--- Document 2 Structure ---" << endl;
    doc2List.displayList();
    return 0;
}