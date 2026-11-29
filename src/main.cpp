#include "analyzer.hpp"
#include "log_parser.hpp"
//Libreria che aggiungie metodi come 'sort' (per ordinae elementi) e 'min' (per calcolare il minimo)
#include <algorithm>
//Librerie che aggiungono metodi come 'stoll', 'stoull' per le conversioni numeriche e tipi di variabili come 'int64_t' (a dimensione fissa)
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace std;

namespace {
  //Stampa su cerr (lo standard error, così non si mescola all'output normale del report)
  //come lanciare il programma e un esempio con argomenti.
  void printUsage(const char* prog_name) {
    //cerr e' un metodo che e' contenuto nella libreria 'iostream' 
    //(noi scriviamo su ques'ultimo 'cerr') e indica l'errore standard.
    cerr << "Uso: " << prog_name
       << " <percorso_log> [window_seconds] [error_threshold]\n"
       << "Esempio: " << prog_name << " data/sample_access.log 60 3\n";
  }

  //Prende una mappa con i conteggi (ad esempio quanti accessi ha avuto ogni IP o ogni endpoint), 
  //li ordina dal più frequente al meno frequente e stampa i primi limit elementi (di default 5).
  void printTopCounts(const string& title, const unordered_map<string, size_t>& counts, size_t limit = 5) {
    vector<pair<string, size_t>> items(counts.begin(), counts.end());
    sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
      if (a.second != b.second) {
        return a.second > b.second;
      }
      return a.first < b.first;
  });

    cout << "\n--- " << title << "---\n";
      if (items.empty()) {
        cout << "(nessun dato)\n";
        return;
      }

    const size_t n = min(limit, items.size());
      for (size_t i = 0; i < n; ++i) {
        cout << " " << items[i].first << ": " << items[i].second << "\n";
      }
  }
} //namespace 
  

  int main (int argc, char *argv[]) {
    //argc (argument count), quanti argomenti sono stati passati da terminale (incluso il nome del programma).
    //Contolla se argc < 2 (manca il percorso del file di log), chiama printUsage(argv[0]) e termina restituendo 1 (codice d'errore).
    if (argc < 2) {
      printUsage(argv[0]);
      return 1;
    }

    const string log_path = argv[1];
    int64_t window_seconds = 60;
    size_t error_threshold = 3;

    if (argc >= 3) {
      window_seconds = stoll(argv[2]);
    }
    if (argc >= 4) {
      error_threshold = static_cast<size_t>(stoull(argv[3]));
    }

    ifstream input(log_path);
    if (!input.is_open()) {
      cerr << "Errore: impossibile aprire il file '" << log_path << "\n";
      return 1;
    }

    sentinel::LogAnalyzer analyzer(window_seconds, error_threshold);
    string line;

    while (getline(input, line)) {
      //Metodo statico di LogParser che restituisce un 'std::optional<LogEntry>'.
      auto parsed = sentinel::LogParser::parseLine(line);
      if (parsed.has_value()) {
        analyzer.processEntry(*parsed);
      }else {
        analyzer.recordMalformedLine();
      }
  }

    const sentinel::AnalysisReport report = analyzer.finalize();

    cout << "=== Log Sentinel Report ===\n"
       << "Righe totali:     " << report.total_lines << "\n"
       << "Righe valide:     " << report.parsed_entries << "\n"
       << "Righe malformate: " << report.malformed_lines << "\n"
       << "Byte totali:      " << report.total_bytes << "\n";

    printTopCounts("Top IP", report.ip_counts);
    printTopCounts("Top Endpoint", report.endpoint_counts);

    cout << "\n--- Alert picchi 5xx ---\n";\
    if (report.alerts.empty()) {
      cout << "Nessun picco 5xx rilevato.\n";
    }else {
      for (const auto& alert : report.alerts) {
        cout <<"  [ALERT] " << alert.message << "\n";
      }
    }  
  return 0;
}
