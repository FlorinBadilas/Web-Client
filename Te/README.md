# 🎬Tema PCOM 2025

### 🔐 Autentificare

- **`login_admin`**  
  Autentifica un administrator in sistem si salveaza cookie-ul de sesiune. Acesta este necesar pentru adaugarea sau stergerea de utilizatori.

- **`logout_admin`**  
  Delogheaza administratorul si curata sesiunea activa.

- **`login`**  
  Autentifica un utilizator obisnuit pe baza de username, parola si admin asociat. Salveaza cookie-ul de sesiune pentru actiuni ulterioare.

- **`logout`**  
  Delogheaza utilizatorul curent si invalideaza token-ul de acces.

- **`get_access`**  
  Genereaza si salveaza token-ul JWT care permite accesul la biblioteca de filme si colectii. Este necesar dupa `login`.

---

### 👤 Management utilizatori (doar admin)

- **`add_user`**  
  Adauga un nou utilizator in sistem, cu username si parola, folosind autentificarea de admin.

- **`get_users`**  
  Afiseaza toti utilizatorii existenti, inclusiv credentialele lor.

- **`delete_user`**  
  Sterge un utilizator din sistem dupa username.

---

### 🎥 Filme

- **`get_movies`**  
  Afiseaza lista tuturor filmelor disponibile in biblioteca.

- **`add_movie`**  
  Adauga un film nou introducand titlu, an, descriere si rating. Este necesar token de acces.

- **`get_movie`**  
  Afiseaza detalii despre un film specificat prin ID.

- **`update_movie`**  
  Actualizeaza informatiile unui film: titlu, an, descriere, rating. Este validat si ID-ul.

- **`delete_movie`**  
  Sterge un film existent din biblioteca.

---

### 📁 Colectii de filme

- **`get_collections`**  
  Afiseaza toate colectiile apartinand utilizatorului logat, cu filmele incluse.

- **`add_collection`**  
  Creeaza o colectie noua de filme, introducand un titlu si lista de filme dupa ID.

- **`get_collection`**  
  Afiseaza detalii despre o colectie: ID, titlu, owner si lista de filme (ID + titlu).

- **`delete_collection`**  
  Sterge o colectie existenta din biblioteca, daca utilizatorul este proprietarul.

- **`add_movie_to_collection`**  
  Adauga un film existent intr-o colectie specificata prin ID.

- **`delete_movie_from_collection`**  
  Elimina un film dintr-o colectie dupa ID-ul colectiei si ID-ul filmului.

---

### ❌ Altele

- **`exit`**  
  Opreste executia programului si inchide clientul.


## 💡 Note

✔ Programul este compatibil cu checker-ul oficial al temei.  
✔ Toate cererile HTTP sunt construite manual, pentru intelegerea completa a protocoalelor.  
✔ Biblioteca folosita pentru parsare JSON: **Parson**.


