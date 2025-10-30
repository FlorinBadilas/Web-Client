# README

## client.c

* `login_admin`:
  Citeste credentiale de admin de la utilizator si transmite o cerere POST la endpoint-ul de autentificare al adminului.
  Afiseaza `Success` daca raspunsul are codul 2xx, altfel `Error`.

* `logout_admin`:
  Trimite o cerere GET de logout pentru admin si verifica codul de raspuns.
  Afiseaza `Success` daca operatia a avut loc cu succes, altfel `Error`.

* `add_user`:
  Citeste username si parola pentru un utilizator nou si construieste un mesaj JSON.
  Trimite cererea POST catre admin/users si afiseaza rezultatul operatiunii.

* `get_users`:
  Solicita lista tuturor utilizatorilor printr-o cerere GET catre admin/users si parseaza raspunsul JSON.
  Afiseaza fiecare utilizator sub formatul `#id: username:password`.

* `delete_user`:
  Citeste username-ul utilizatorului de sters si construieste endpoint-ul corespunzator.
  Trimite cererea DELETE si afiseaza `Success` sau `Error` in functie de status.

* `login`:
  Citeste credentiale de utilizator si numele adminului, construieste obiectul JSON cu campul `admin_username`.
  Trimite cererea POST catre user/login si afiseaza `Success` sau `Error`.

* `get_access`:
  Solicita token JWT printr-o cerere GET la library/access dupa ce utilizatorul s-a autentificat.
  Extrage tokenul din raspuns, il stocheaza global si afiseaza `Success` sau `Error`.

* `logout`:
  Trimite cererea GET de logout pentru utilizator si sterge tokenul JWT din memorie daca operatia reuseste.
  Afiseaza `Success` sau `Error`.

* `get_movies`:
  Solicita lista filmelor disponibile prin GET la library/movies cu header Authorization.
  Paraseaza JSON-ul si afiseaza fiecare film sub formatul `#id: titlu`.

* `add_movie`:
  Citeste detaliile filmului (titlu, an, descriere, rating) si construieste obiectul JSON.
  Trimite POST catre library/movies si afiseaza `Success` sau `Error`.

* `get_movie`:
  Citeste id-ul filmului, solicita detaliile prin GET la library/movies/{id} si parseaza JSON-ul.
  Afiseaza campurile `title`, `year`, `rating` si `description`.

* `update_movie`:
  Citeste id-ul filmului si noile date, construieste JSON-ul actualizat.
  Trimite PUT la library/movies/{id} si afiseaza `Success` sau `Error`.

* `delete_movie`:
  Citeste id-ul filmului si trimite cererea DELETE la library/movies/{id}.
  Afiseaza `Success` sau `Error`.

* `get_collections`:
  Solicita lista colectiilor utilizatorului prin GET la library/collections cu token.
  Afiseaza fiecare colectie in format `#id titlu (owner: username)`.

* `add_collection`:
  Citeste titlul colectiei si numarul de filme, apoi id-urile filmelor.
  Creaza colectia prin POST si adauga filmele pe rand in colectie.

* `add_movie_to_collection`:
  Citeste id-ul colectiei si id-ul filmului, construieste JSON-ul cu campul `id`.
  Trimite POST la collections/{id}/movies si afiseaza `Error` daca operatia esueaza.

* `get_collection`:
  Citeste id-ul colectiei, solicita detalii prin GET la collections/{id} si parseaza JSON-ul.
  Afiseaza `title`, `owner` si lista de filme cu `#id: titlu`.

* `delete_collection`:
  Citeste id-ul colectiei si trimite DELETE la collections/{id}.
  Afiseaza `Success` sau `Error`.

* `delete_movie_from_collection`:
  Citeste id-ul colectiei si id-ul filmului, trimite DELETE la collections/{cid}/movies/{mid}.
  Afiseaza `Success` sau `Error`.

* `exit`:
  Seteaza flagul global pentru a iesi din bucla principala si incheie programul fara a apela `exit()` direct.

## utils.c

* ***http\_request\_core***: deschide socket TCP, trimite cerere HTTP (GET/POST/PUT/DELETE), primeste raspuns.
* **parse\_url, tcp\_connect, http\_send\_request**: ajutoare pentru analiza URL si comunicare socket.
* **get\_status\_code, get\_body**: parseaza codul HTTP si extrage corpul JSON.
* **http\_get/post/put/delete**: wrapper-e pentru metode HTTP.
* **http\_\*\_auth**: versiuni cu Authentication header preluat din `jwt_token`.
* **json\_build\_**\* si **json\_parse\_value/json\_free\_value**: generare si parsare JSON cu Parson.


* Parson este o biblioteca C simpla, cu API clar pentru parsare/construire JSON.
* Usor de integrat, fara dependinte externe.
* Performanta buna pentru operatiuni de dimensiuni mici-mediu.

# Web-Client
