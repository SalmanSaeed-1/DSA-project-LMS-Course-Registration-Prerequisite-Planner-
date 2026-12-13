#ifndef DATA_STORE_H
#define DATA_STORE_H

// Saving and loading all data as text files in one folder.
//
// Every file has one record per line with fields separated by '|'. Blank
// lines and lines starting with '#' are ignored, so each file starts with a
// comment describing its format. A missing file counts as an empty one.
//
//   users.txt          role|username|name|password hash   (role: faculty or admin)
//   students.txt       regNo|name|password hash
//   courses.txt        code|title|credits|capacity|teacher
//   prerequisites.txt  course|prerequisite
//   enrollments.txt    course|regNo                (class list order)
//   waitlists.txt      course|regNo                (first in line first)
//   transcripts.txt    regNo|course|grade|credits  (oldest attempt first)
//
// Files are loaded in this order, because later files refer to earlier ones.

#include <string>

class University;

namespace DataStore {

// Replace everything in `university` with the data in `folder`. On failure the
// university is left empty and `error` says which file and line was wrong.
bool load(University& university, const std::string& folder, std::string& error);

// Write everything to `folder` (created if missing). Students and users are
// written sorted, so saving unchanged data gives identical files.
bool save(const University& university, const std::string& folder, std::string& error);

}  // namespace DataStore

#endif // DATA_STORE_H
