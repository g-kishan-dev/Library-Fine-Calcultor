
const $ = id => document.getElementById(id);

let records = [];

const money = n => '₹' + Number(n).toFixed(2);


// Get today's date in YYYY-MM-DD format
function todayISO() {
    const d = new Date();

    return [
        d.getFullYear(),
        String(d.getMonth() + 1).padStart(2, '0'),
        String(d.getDate()).padStart(2, '0')
    ].join('-');
}


// Calculate expected return date using taken date + due days
function calculateDueDate(takenDate, dueDays) {
    if (!takenDate || !dueDays || Number(dueDays) < 1) {
        return '';
    }

    const [year, month, day] = takenDate.split('-').map(Number);

    const date = new Date(year, month - 1, day);

    date.setDate(date.getDate() + Number(dueDays));

    return [
        date.getFullYear(),
        String(date.getMonth() + 1).padStart(2, '0'),
        String(date.getDate()).padStart(2, '0')
    ].join('-');
}


// Automatically update expected return date
function updateDueDate() {
    const takenDate = $('taken').value;
    const dueDays = $('dueDays').value;

    $('due').value = calculateDueDate(takenDate, dueDays);
}


// Initialize date fields
$('taken').value = todayISO();
$('returned').value = todayISO();
$('dueDays').value = 7;
updateDueDate();


// Update expected return date whenever inputs change
$('taken').addEventListener('change', updateDueDate);
$('dueDays').addEventListener('input', updateDueDate);


// Handle API requests
async function request(url, options) {
    const r = await fetch(url, options);

    const data = await r.json();

    if (!r.ok) {
        throw Error(data.error || 'Request failed');
    }

    return data;
}


// Display records in the table
function render() {
    const q = $('search').value.toLowerCase();

    const shown = records.filter(x =>
        (x.title + ' ' + x.student).toLowerCase().includes(q)
    );

    $('records').innerHTML = shown.map(x => `
        <tr>
            <td>
                <b>${esc(x.title)}</b>
                <br>
                ${esc(x.student || '—')}
            </td>

            <td>${x.due}</td>
            <td>${x.returned}</td>
            <td>${x.days}</td>
            <td>${money(x.fine)}</td>

            <td>
                <button class="delete" data-id="${x.id}">
                    Delete
                </button>
            </td>
        </tr>
    `).join('') || `
        <tr>
            <td colspan="6">No records yet.</td>
        </tr>
    `;

    // Update summary information
    $('bookCount').textContent = records.length;

    $('lateCount').textContent = records.filter(
        x => x.days > 0
    ).length;

    $('totalFine').textContent = money(
        records.reduce((s, x) => s + Number(x.fine), 0)
    );
}


// Escape special HTML characters
function esc(s) {
    return String(s).replace(/[&<>"']/g, c => ({
        '&': '&amp;',
        '<': '&lt;',
        '>': '&gt;',
        '"': '&quot;',
        "'": '&#39;'
    }[c]));
}


// Load records from server
async function load() {
    try {
        records = await request('/api/books');
        render();

    } catch (e) {
        $('message').textContent = e.message;
    }
}


// Add a new book record
$('bookForm').addEventListener('submit', async e => {
    e.preventDefault();

    // Recalculate before submitting
    updateDueDate();

    if (!$('due').value) {
        $('message').textContent =
            'Please enter a valid book taken date and due days.';
        return;
    }

    const body = new URLSearchParams(
        new FormData(e.target)
    );

    try {
        await request('/api/add', {
            method: 'POST',

            headers: {
                'Content-Type': 'application/x-www-form-urlencoded'
            },

            body
        });

        $('message').textContent = 'Book added successfully.';

        // Reset form
        e.target.reset();

        // Restore default values
      $('taken').value = todayISO();
      $('returned').value = todayISO(); 
        $('dueDays').value = 7;

updateDueDate();

        await load();

    } catch (err) {
        $('message').textContent = err.message;
    }
});


// Delete a book record
$('records').addEventListener('click', async e => {
    if (!e.target.dataset.id) {
        return;
    }

    try {
        await request(
            '/api/books?id=' + e.target.dataset.id,
            { method: 'DELETE' }
        );

        await load();

    } catch (err) {
        $('message').textContent = err.message;
    }
});


// Search records
$('search').addEventListener('input', render);


// Export records
$('export').addEventListener('click', async () => {
    try {
        const r = await request('/api/export');

        $('message').textContent = r.message;

    } catch (e) {
        $('message').textContent = e.message;
    }
});


// Convert dates into YYYY-MM-DD format
function toISODate(value) {

    if (value instanceof Date && !isNaN(value)) {
        return [
            value.getFullYear(),
            String(value.getMonth() + 1).padStart(2, '0'),
            String(value.getDate()).padStart(2, '0')
        ].join('-');
    }

    if (typeof value === 'number') {
        const d = XLSX.SSF.parse_date_code(value);

        if (d) {
            return `${d.y}-${String(d.m).padStart(2, '0')}-${String(d.d).padStart(2, '0')}`;
        }
    }

    const s = String(value ?? '').trim();

    if (/^\d{4}-\d{1,2}-\d{1,2}$/.test(s)) {
        const [y, m, d] = s.split('-');

        return `${y}-${m.padStart(2, '0')}-${d.padStart(2, '0')}`;
    }

    return s;
}


// Escape special characters for CSV
function csvEscape(v) {
    const s = String(v ?? '');

    return /[",\n\r]/.test(s)
        ? '"' + s.replace(/"/g, '""') + '"'
        : s;
}


// Import CSV or Excel file
$('importButton').addEventListener('click', async () => {

    const file = $('importFile').files[0];

    if (!file) {
        $('importStatus').textContent =
            'Please choose a CSV or Excel file first.';
        return;
    }

    try {
        $('importStatus').textContent = 'Reading file...';

        if (typeof XLSX === 'undefined') {
            throw Error(
                'Spreadsheet reader did not load. Check your internet connection and reload the page.'
            );
        }

        let rows;

        // Read CSV file
        if (/\.csv$/i.test(file.name)) {

            const text = await file.text();

            const wb = XLSX.read(text, {
                type: 'string'
            });

            rows = XLSX.utils.sheet_to_json(
                wb.Sheets[wb.SheetNames[0]],
                {
                    header: 1,
                    raw: false
                }
            );

        } else {

            // Read Excel file
            const buf = await file.arrayBuffer();

            const wb = XLSX.read(buf, {
                type: 'array',
                cellDates: true
            });

            rows = XLSX.utils.sheet_to_json(
                wb.Sheets[wb.SheetNames[0]],
                {
                    header: 1,
                    raw: true
                }
            );
        }


        // Check spreadsheet data
        if (!rows || rows.length < 2) {
            throw Error('The spreadsheet has no data rows.');
        }


        // Read column headings
        const headers = rows[0].map(x =>
            String(x ?? '').trim().toLowerCase()
        );

        const find = (...names) =>
            headers.findIndex(h => names.includes(h));


        // Find column positions
        const titleIndex = find('book title', 'title');

        const studentIndex = find('student name', 'student');

        const takenIndex = find(
            'book taken date',
            'taken date',
            'issue date'
        );

        const daysIndex = find(
            'due days',
            'allowed days',
            'return days'
        );

        const dueIndex = find('due date', 'due');

        const returnedIndex = find(
            'return date',
            'returned'
        );

        const rateIndex = find(
            'fine rate',
            'rate',
            'fine per day'
        );


        // Validate required columns
        if (
            titleIndex < 0 ||
            studentIndex < 0 ||
            returnedIndex < 0 ||
            rateIndex < 0
        ) {
            throw Error(
                'Required columns: Book Title, Student Name, Return Date and Fine Rate.'
            );
        }

        if (
            dueIndex < 0 &&
            (takenIndex < 0 || daysIndex < 0)
        ) {
            throw Error(
                'Provide either a Due Date column or both Book Taken Date and Due Days columns.'
            );
        }


        // Prepare data for server
        const lines = [
            'Book Title,Student Name,Due Date,Return Date,Fine Rate'
        ];


        for (let r = 1; r < rows.length; r++) {

            const row = rows[r];

            if (
                !row ||
                row.every(v => String(v ?? '').trim() === '')
            ) {
                continue;
            }

            const title = String(
                row[titleIndex] ?? ''
            ).trim();

            const student = String(
                row[studentIndex] ?? ''
            ).trim();

            const takenDate = takenIndex >= 0
                ? toISODate(row[takenIndex])
                : '';

            const dueDays = daysIndex >= 0
                ? Number(row[daysIndex])
                : 0;

            let dueDate = dueIndex >= 0
                ? toISODate(row[dueIndex])
                : '';

            // Calculate due date from taken date and due days
            if (takenDate && dueDays > 0) {
                dueDate = calculateDueDate(
                    takenDate,
                    dueDays
                );
            }

            const returnedDate = toISODate(
                row[returnedIndex]
            );

            const fineRate = String(
                row[rateIndex] ?? '2'
            ).trim();


            // Validate each row
            if (
                !title ||
                !student ||
                !dueDate ||
                !returnedDate ||
                !fineRate
            ) {
                throw Error(
                    `Missing required data in spreadsheet row ${r + 1}.`
                );
            }


            // Add the row
            const normalized = [
                title,
                student,
                dueDate,
                returnedDate,
                fineRate
            ];

            lines.push(
                normalized.map(csvEscape).join(',')
            );
        }


        if (lines.length === 1) {
            throw Error('No valid records found.');
        }


        // Send data to server
        const result = await request('/api/import', {
            method: 'POST',

            headers: {
                'Content-Type': 'text/csv; charset=utf-8'
            },

            body: lines.join('\n')
        });


        $('importStatus').textContent = result.message;

        $('importFile').value = '';

        await load();

    } catch (err) {
        $('importStatus').textContent =
            'Import failed: ' + err.message;
    }
});


// Load records when website opens
load();
