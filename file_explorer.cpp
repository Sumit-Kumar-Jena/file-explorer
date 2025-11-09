#include <iostream>
#include <filesystem>
#include <fstream>
#include <vector>
#include <algorithm>
#include <cctype>
#include <string>

using namespace std;
namespace fs = std::filesystem;

// ---------- Helpers ----------
string toLower(string s){ transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); }); return s; }

void pressEnter(){
    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// =============================================================
// ===================== DAY 1: BASICS =========================
// List items in a directory (name, type, size if file)
// =============================================================
void list_dir(const fs::path& p){
    if(!fs::exists(p) || !fs::is_directory(p)){
        cout << "Not a directory: " << p << "\n"; return;
    }
    cout << "\n[DAY 1] Listing: " << p << "\n";
    cout << "---------------------------------------------\n";
    for(const auto& entry : fs::directory_iterator(p)){
        auto name = entry.path().filename().string();
        if(entry.is_directory()){
            cout << "[DIR ] " << name << "\n";
        }else if(entry.is_regular_file()){
            cout << "[FILE] " << name << "  (" << file_size(entry.path()) << " bytes)\n";
        }else{
            cout << "[OTHR] " << name << "\n";
        }
    }
}

// =============================================================
// ================= DAY 2: NAVIGATION =========================
// Change directory into a child; go up to parent
// =============================================================
bool change_dir(fs::path& current, const string& target){
    fs::path np = (target == "." ? current : current / target);
    if(fs::exists(np) && fs::is_directory(np)){
        current = fs::canonical(np);
        return true;
    }
    cout << "Cannot enter: " << target << "\n";
    return false;
}
bool up_dir(fs::path& current){
    if(current.has_parent_path()){
        current = fs::canonical(current.parent_path());
        return true;
    }
    cout << "Already at root.\n";
    return false;
}

// =============================================================
// ============== DAY 3: FILE MANIPULATION =====================
// create file/dir, copy, move (rename), delete
// =============================================================
bool create_file(const fs::path& p, const string& content=""){
    if(fs::exists(p)){ cout << "Exists: " << p << "\n"; return false; }
    ofstream f(p);
    if(!f){ cout << "Failed to create file.\n"; return false; }
    f << content;
    return true;
}
bool create_dir(const fs::path& p){
    if(fs::exists(p)){ cout << "Exists: " << p << "\n"; return false; }
    return fs::create_directories(p);
}
bool copy_any(const fs::path& src, const fs::path& dst){
    if(!fs::exists(src)){ cout << "Missing: " << src << "\n"; return false; }
    try{
        if(fs::is_directory(src)){
            fs::copy(src, dst, fs::copy_options::recursive | fs::copy_options::skip_existing);
        }else{
            fs::copy_file(src, dst, fs::copy_options::skip_existing);
        }
        return true;
    }catch(const std::exception& e){ cout << "Copy error: " << e.what() << "\n"; return false; }
}
bool move_any(const fs::path& src, const fs::path& dst){
    try{ fs::rename(src, dst); return true; }
    catch(const std::exception& e){ cout << "Move error: " << e.what() << "\n"; return false; }
}
bool delete_any(const fs::path& p){
    if(!fs::exists(p)){ cout << "Missing: " << p << "\n"; return false; }
    try{
        if(fs::is_directory(p)) fs::remove_all(p);
        else fs::remove(p);
        return true;
    }catch(const std::exception& e){ cout << "Delete error: " << e.what() << "\n"; return false; }
}

// =============================================================
// ================== DAY 4: SEARCH ============================
// Recursive name search (case-insensitive substring)
// =============================================================
void search_name(const fs::path& root, const string& needle){
    if(!fs::exists(root)){ cout << "Path not found.\n"; return; }
    string q = toLower(needle);
    cout << "\n[DAY 4] Search results for \"" << needle << "\" under " << root << ":\n";
    size_t count = 0;
    for(auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied);
        it != fs::recursive_directory_iterator(); ++it){
        try{
            string name = it->path().filename().string();
            if(toLower(name).find(q) != string::npos){
                cout << it->path().string() << "\n";
                ++count;
            }
        }catch(...){ /* skip unreadable */ }
    }
    if(count==0) cout << "No matches.\n";
}

// =============================================================
// ============== DAY 5: PERMISSIONS ===========================
// Show and set POSIX-like permissions (octal e.g., 755, 644)
// =============================================================
void show_perms(const fs::path& p){
    if(!fs::exists(p)){ cout << "Missing: " << p << "\n"; return; }
    fs::perms pr = fs::status(p).permissions();

    auto has = [&](fs::perms bit){ return (pr & bit) != fs::perms::none; };

    cout << "\n[DAY 5] Permissions for " << p << ":\n";
    cout << "Owner: " << (has(fs::perms::owner_read) ? "r" : "-")
                    << (has(fs::perms::owner_write)? "w" : "-")
                    << (has(fs::perms::owner_exec) ? "x" : "-") << "\n";
    cout << "Group: " << (has(fs::perms::group_read) ? "r" : "-")
                    << (has(fs::perms::group_write)? "w" : "-")
                    << (has(fs::perms::group_exec) ? "x" : "-") << "\n";
    cout << "Other: " << (has(fs::perms::others_read)? "r" : "-")
                    << (has(fs::perms::others_write)? "w" : "-")
                    << (has(fs::perms::others_exec)? "x" : "-") << "\n";
}

fs::perms perms_from_octal(int mode){
    fs::perms p = fs::perms::none;
    if(mode & 0400) p |= fs::perms::owner_read;
    if(mode & 0200) p |= fs::perms::owner_write;
    if(mode & 0100) p |= fs::perms::owner_exec;
    if(mode & 0040) p |= fs::perms::group_read;
    if(mode & 0020) p |= fs::perms::group_write;
    if(mode & 0010) p |= fs::perms::group_exec;
    if(mode & 0004) p |= fs::perms::others_read;
    if(mode & 0002) p |= fs::perms::others_write;
    if(mode & 0001) p |= fs::perms::others_exec;
    return p;
}
bool set_perms_octal(const fs::path& p, const string& oct){
    if(oct.size() < 3 || oct.size() > 4){ cout << "Use 3 or 4 digit octal (e.g., 755 or 0644)\n"; return false; }
    int m = 0;
    try{
        // allow leading 0; base 8
        m = stoi(oct, nullptr, 8);
    }catch(...){ cout << "Invalid octal.\n"; return false; }
    try{
        fs::permissions(p, perms_from_octal(m), fs::perm_options::replace);
        return true;
    }catch(const std::exception& e){ cout << "Perm error: " << e.what() << "\n"; return false; }
}

// =============================================================
// =========================== UI ==============================
void print_menu(const fs::path& current){
    cout << "\n=============================================\n";
    cout << "File Explorer  (cwd: " << current << ")\n";
    cout << "1. [DAY 1] List current directory\n";
    cout << "2. [DAY 2] Enter directory\n";
    cout << "3. [DAY 2] Go to parent directory\n";
    cout << "4. [DAY 3] Create file\n";
    cout << "5. [DAY 3] Create folder\n";
    cout << "6. [DAY 3] Copy (file/folder)\n";
    cout << "7. [DAY 3] Move/Rename (file/folder)\n";
    cout << "8. [DAY 3] Delete (file/folder)\n";
    cout << "9. [DAY 4] Search by name (recursive)\n";
    cout << "10. [DAY 5] Show permissions\n";
    cout << "11. [DAY 5] Set permissions (octal)\n";
    cout << "0. Exit\n";
    cout << "Select: ";
}

int main(int argc, char* argv[]){
    fs::path current = (argc >= 2 ? fs::path(argv[1]) : fs::current_path());
    try{ current = fs::canonical(current); }catch(...){ /* keep as is if not resolvable */ }

    while(true){
        print_menu(current);
        int choice; 
        if(!(cin >> choice)) break;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if(choice == 0) break;

        switch(choice){
            case 1:{
                list_dir(current);
                pressEnter();
            }break;
            case 2:{
                cout << "Enter folder name (relative or .): ";
                string name; getline(cin, name);
                if(change_dir(current, name)) list_dir(current);
                pressEnter();
            }break;
            case 3:{
                up_dir(current);
                pressEnter();
            }break;
            case 4:{
                cout << "New file name: ";
                string nm; getline(cin, nm);
                cout << "Optional initial content (single line): ";
                string content; getline(cin, content);
                cout << (create_file(current / nm, content) ? "Created.\n" : "Failed.\n");
                pressEnter();
            }break;
            case 5:{
                cout << "New folder name: ";
                string nm; getline(cin, nm);
                cout << (create_dir(current / nm) ? "Created.\n" : "Failed.\n");
                pressEnter();
            }break;
            case 6:{
                cout << "Source (relative or absolute): ";
                string s; getline(cin, s);
                cout << "Destination path: ";
                string d; getline(cin, d);
                cout << (copy_any(fs::path(s).is_absolute()? fs::path(s): current/s,
                                  fs::path(d).is_absolute()? fs::path(d): current/d)
                        ? "Copied.\n":"Failed.\n");
                pressEnter();
            }break;
            case 7:{
                cout << "Source (relative or absolute): ";
                string s; getline(cin, s);
                cout << "Destination path/name: ";
                string d; getline(cin, d);
                cout << (move_any(fs::path(s).is_absolute()? fs::path(s): current/s,
                                  fs::path(d).is_absolute()? fs::path(d): current/d)
                        ? "Moved/Renamed.\n":"Failed.\n");
                pressEnter();
            }break;
            case 8:{
                cout << "Target to delete (relative or absolute): ";
                string t; getline(cin, t);
                cout << (delete_any(fs::path(t).is_absolute()? fs::path(t): current/t)
                        ? "Deleted.\n":"Failed.\n");
                pressEnter();
            }break;
            case 9:{
                cout << "Name contains: ";
                string q; getline(cin, q);
                search_name(current, q);
                pressEnter();
            }break;
            case 10:{
                cout << "Path (blank for current): ";
                string p; getline(cin, p);
                fs::path tgt = p.empty()? current : (fs::path(p).is_absolute()? fs::path(p): current/p);
                show_perms(tgt);
                pressEnter();
            }break;
            case 11:{
                cout << "Path: ";
                string p; getline(cin, p);
                cout << "Octal (e.g., 755 or 0644): ";
                string oct; getline(cin, oct);
                fs::path tgt = fs::path(p).is_absolute()? fs::path(p): current/p;
                cout << (set_perms_octal(tgt, oct) ? "Permissions updated.\n":"Failed.\n");
                pressEnter();
            }break;
            default: cout << "Invalid option.\n"; break;
        }
    }

    cout << "Goodbye!\n";
    return 0;
}
