LIBRARY FINE CALCULATOR - CSV / EXCEL IMPORT

1. Open Terminal and move to this project folder (the folder containing src, include, frontend, data, output).
2. Compile the C web server:
   gcc -Wall -Wextra -I include src/server.c src/date_entry.c src/late_day_calculator.c src/fine_logic.c src/summary_viewer.c src/file_exporter.c -o output/library_server
3. Start the server:
   ./output/library_server
4. Open Chrome at:
   http://localhost:8081/
5. In the Import CSV / Excel section, select a .csv, .xlsx, or .xls file and click Import and calculate fines.

SPREADSHEET FORMAT
The first worksheet (or first CSV header row) must contain these columns:
Book Title | Student Name | Due Date | Return Date | Fine Rate

Header matching is case-insensitive. Accepted aliases include Title, Student, Due, Returned, Rate, and Fine per day.
Dates must be YYYY-MM-DD. Fine Rate must be a non-negative number.
The imported rows are added to the current in-memory records and the full current list is written to:
data/library_fine_summary.csv

IMPORTANT LIMITATIONS
- The project currently supports up to 100 records in memory.
- Imported data is saved to the CSV export file, but the server does not yet reload records from CSV on restart. The in-memory list is cleared when the server stops.
- Excel reading uses the SheetJS CDN, so an internet connection is needed when loading the website. CSV import also currently uses the same browser library.
- Keep Terminal/server running while using the website.
- Port 8081 is used because port 8080 was previously occupied on the test machine.
