package main

import (
    "context"
    "crypto/sha256"
    "encoding/hex"
    "encoding/json"
    "log"
    "net/http"
    "os"
    "strconv"
    "strings"
    "sync"
    "time"
)

type Transaction struct {
    ID        string `json:"id"`
    From      string `json:"from"`
    To        string `json:"to"`
    Amount    int64  `json:"amount"`
    Timestamp int64  `json:"timestamp"`
}

type Block struct {
    Index        int           `json:"index"`
    Timestamp    int64         `json:"timestamp"`
    Transactions []Transaction `json:"transactions"`
    PreviousHash string        `json:"previousHash"`
    Nonce        uint64        `json:"nonce"`
    Hash         string        `json:"hash"`
}

type Chain struct { mu sync.RWMutex; blocks []Block; pending []Transaction; peers map[string]struct{} }

func hashBlock(b Block) string {
    payload, _ := json.Marshal(struct { Index int; Timestamp int64; Transactions []Transaction; PreviousHash string; Nonce uint64 }{b.Index, b.Timestamp, b.Transactions, b.PreviousHash, b.Nonce})
    sum := sha256.Sum256(payload)
    return hex.EncodeToString(sum[:])
}
func mine(b Block) Block { for { b.Hash = hashBlock(b); if strings.HasPrefix(b.Hash, "0000") { return b }; b.Nonce++ } }
func newChain() *Chain { genesis := Block{Index: 0, Timestamp: time.Now().Unix(), Transactions: []Transaction{}, PreviousHash: "0"}; genesis = mine(genesis); return &Chain{blocks: []Block{genesis}, peers: map[string]struct{}{}} }
func (c *Chain) addTransaction(t Transaction) { c.mu.Lock(); defer c.mu.Unlock(); if t.ID == "" { t.ID = strconv.FormatInt(time.Now().UnixNano(), 10) }; if t.Timestamp == 0 { t.Timestamp = time.Now().Unix() }; c.pending = append(c.pending, t) }
func (c *Chain) minePending() Block { c.mu.Lock(); defer c.mu.Unlock(); previous := c.blocks[len(c.blocks)-1]; b := Block{Index: previous.Index + 1, Timestamp: time.Now().Unix(), Transactions: append([]Transaction(nil), c.pending...), PreviousHash: previous.Hash}; b = mine(b); c.blocks = append(c.blocks, b); c.pending = nil; return b }
func (c *Chain) valid() bool { c.mu.RLock(); defer c.mu.RUnlock(); for i, b := range c.blocks { if b.Hash != hashBlock(b) || (i > 0 && b.PreviousHash != c.blocks[i-1].Hash) { return false } }; return true }

func main() {
    chain := newChain(); mux := http.NewServeMux()
    mux.HandleFunc("/healthz", func(w http.ResponseWriter, _ *http.Request) { writeJSON(w, 200, map[string]any{"status":"ok", "chainValid":chain.valid()}) })
    mux.HandleFunc("/v1/blocks", func(w http.ResponseWriter, r *http.Request) { if r.Method == http.MethodPost { b := chain.minePending(); writeJSON(w, 201, b); return }; chain.mu.RLock(); defer chain.mu.RUnlock(); writeJSON(w, 200, chain.blocks) })
    mux.HandleFunc("/v1/transactions", func(w http.ResponseWriter, r *http.Request) { if r.Method != http.MethodPost { writeJSON(w, 200, chain.pending); return }; var t Transaction; if json.NewDecoder(r.Body).Decode(&t) != nil || t.From == "" || t.To == "" || t.Amount <= 0 { writeJSON(w, 400, map[string]string{"error":"from, to and positive amount are required"}); return }; chain.addTransaction(t); writeJSON(w, 202, t) })
    mux.HandleFunc("/v1/peers", func(w http.ResponseWriter, r *http.Request) { if r.Method == http.MethodPost { var p struct{ Address string `json:"address"` }; _ = json.NewDecoder(r.Body).Decode(&p); if p.Address != "" { chain.mu.Lock(); chain.peers[p.Address] = struct{}{}; chain.mu.Unlock() } }; chain.mu.RLock(); defer chain.mu.RUnlock(); peers := make([]string, 0, len(chain.peers)); for p := range chain.peers { peers = append(peers, p) }; writeJSON(w, 200, peers) })
    addr := os.Getenv("PORT"); if addr == "" { addr = "8080" }; srv := &http.Server{Addr: ":"+addr, Handler: logging(mux), ReadHeaderTimeout: 5*time.Second}
    log.Printf("blockchain node listening on %s", srv.Addr); log.Fatal(srv.ListenAndServe())
}
func writeJSON(w http.ResponseWriter, status int, v any) { w.Header().Set("Content-Type", "application/json"); w.WriteHeader(status); _ = json.NewEncoder(w).Encode(v) }
func logging(next http.Handler) http.Handler { return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) { ctx, cancel := context.WithTimeout(r.Context(), 10*time.Second); defer cancel(); next.ServeHTTP(w, r.WithContext(ctx)) }) }
