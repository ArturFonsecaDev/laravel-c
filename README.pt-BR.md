# Laravel C

[English](README.md) · **Português brasileiro**

### A elegância do Laravel. A paz de espírito de mexer com ponteiro.

**Rotas expressivas, models fluentes e a possibilidade de descobrir o que é um core dump numa terça-feira.**

O Laravel C tem uma proposta simples: trazer o conforto do Laravel para uma linguagem em que a memória é sua. O problema também.

Tem controller, tem `User.find(1)`, tem Artisan. Só não tem ninguém passando atrás de você para recolher a memória que ficou no chão.

O C é de **Confia**.

> É uma paródia independente, sem vínculo com o Laravel ou seus mantenedores. O servidor funciona, o endpoint consulta o banco e o benchmark roda de verdade. A parte delirante ficou por conta do planejamento estratégico.

## De quem foi essa ideia?

Vimos o **[pihedy/laravel-cobol](https://github.com/pihedy/laravel-cobol)** e pensamos: “Se fizeram em COBOL, dá para fazer em C”.

Até aí, tudo bem. O problema foi abrir o editor em vez de fechar a aba.

A inspiração veio de lá. O código daqui é uma implementação independente em C. Cada projeto responde pelos próprios ponteiros e pelas próprias escolhas de vida.

## Mas por que C?

Porque faltava emoção no CRUD.

Você cria uma rota, busca um usuário e devolve um JSON. A experiência é familiar. De vez em quando, também precisa lembrar quem é dono da memória. É o tipo de proximidade com a máquina que nenhum programa de integração de equipe consegue oferecer.

| Você pediu | A gente entregou |
|---|---|
| Uma rota bonita | `Route.get(...)` |
| Um model fácil de usar | `User.find(1)` |
| Escalabilidade | Quatro processos, cada um cuidando da própria vida |
| Gerenciamento de memória | Agora é com você, campeão |
| Serverless | Com o ponteiro errado, o servidor some mesmo |
| Uma solução moderna | Colocamos no Docker. Discussão encerrada. |
| IA no projeto | A IA escreveu C e alguém clicou em “permitir” |
| Custo zero | O custo aparece quando você abre o debugger |
| Suporte enterprise | Pode abrir issue. A preocupação é garantida. |

## Quero rodar essa ideia duvidosa

Precisa de Docker Engine, Compose v2 e um shell POSIX. Se tiver Make, são três comandos:

```sh
make up
make smoke
make bench
```

O primeiro sobe o ambiente. O segundo confere se as APIs funcionam. O terceiro passa uns 12 minutos transformando a piada em planilha.

As duas aplicações ficam disponíveis em:

- **Laravel C:** <http://localhost:8080/api/users/1>
- **Laravel PHP, para comparar:** <http://localhost:8081/api/users/1>

Os dois endpoints buscam o mesmo registro no PostgreSQL e retornam:

```json
{"id":1,"name":"Taylor","email":"taylor@example.com"}
```

Os containers já trazem compilador, PHP, Composer, PostgreSQL e gerador de carga. Você não precisa instalar essas ferramentas na máquina. O primeiro build demora um pouco porque ainda não inventamos dependência por telepatia.

<details>
<summary>Não tenho Make. Já não chega o C?</summary>

```sh
docker compose up --build -d --wait
docker compose cp laravel:/app/composer.lock baseline/laravel/composer.lock
sh scripts/smoke.sh
sh scripts/bench.sh
docker compose down
```

</details>

Para parar, use `make down`. O volume do banco fica salvo. As portas são expostas só no localhost, e as credenciais e a chave da aplicação no Compose são próprias desse ambiente descartável de benchmark.

## Pelo menos a rota ficou bonita

```c
// routes/api.c
return Route.get("/api/users/{id}", UserController.show);
```

É C de verdade. Por trás da fachada tem um ponteiro de função, mas ele está de camisa social e atende por `Route`.

## Tem até um Eloquent de bolso

O model inteiro é isto:

```c
// app/Models/User.c
MODEL(User, "users", "id, name, email");
```

No controller:

```c
respond_model(request, User.find(id));
```

Se quiser encadear a consulta:

```c
respond_model(request, User.query().where("id", 1).first());
```

Só não ficou `User::find(1)` porque C não aceita `::`. Ficou `User.find(1)`. Uma melhora de 50% no overhead da chamada de função, e ninguém teve que marcar reunião para isso!

`respond_model` usa o resultado para montar a resposta e libera seus atributos. Se você pegar o resultado para usar por conta própria, precisa liberá-lo depois:

```c
ModelResult user = User.find(1);

// Use os atributos. Depois, devolva a memória.
model_release(&user);
```

O ORM faz o mínimo necessário: `find`, filtro por um único `id` inteiro e `first`. Não faz escrita, relacionamentos ou filtros arbitrários. Cada thread guarda uma consulta fluente por vez: termine a cadeia antes de começar outra, sem manter dois builders em paralelo. `find` não altera essa cadeia.

O endpoint aceita IDs inteiros positivos de 32 bits. Retorna `200` quando encontra o usuário, `400` para ID inválido, `404` para rota ou usuário inexistente, `405` para método não suportado e `503` se o banco estiver indisponível.

[Detalhes da API, em inglês](docs/API.md).

## O que funciona e o que já está no slide

| Recurso | O que existe no código | O que vai na apresentação |
|---|---|---|
| Rotas GET | Um parâmetro `{id}` no final da rota | Repensamos a web |
| Controllers | Funcionam | Reinventamos o MVC |
| Models | Consultas de leitura | Eloquent com foco no essencial |
| PostgreSQL | Consultas parametrizadas via libpq | Plataforma de dados |
| JSON | Serialização via json-c | Ecossistema de integrações |
| Artisan | `serve`, `list` e `--version` | Ferramentas que multiplicam a produtividade |
| Benchmark | Testa os dois projetos e valida cada resposta | O gráfico que vai fechar o investimento |
| Blade | Ainda não tem | Está sendo avaliado pelo time de produto |
| Filas | Ainda não tem | Já temos bastante coisa para depois |
| Autenticação | Ainda não tem | Vamos falar de outro assunto? |
| Garbage collector | Não tem | Autonomia para quem desenvolve |
| Segundo endpoint | Ainda não tem | Precisamos contratar |

O HTTP é tratado pelo libevent. Cada worker cria sua conexão com o PostgreSQL depois do fork e a reutiliza nas requisições. O roteamento, a leitura do banco e a hidratação dos models estão implementados.

É uma aplicação pequena, com algumas facilidades de framework. O Laravel continua fazendo muito mais coisa. Aqui a gente busca um usuário e fala sobre isso com uma confiança desproporcional.

## A piada foi longe e ganhou benchmark

Resolvemos medir. Afinal, depois de escrever um ORM em C para buscar um único usuário, gastar mais 12 minutos no teste parecia bastante razoável.

A [primeira execução completa](benchmarks/2026-12-04/report.md) usou o endpoint `GET /api/users/1`, com uma consulta real ao PostgreSQL por requisição. Havia Nginx na frente dos dois projetos e quatro workers por aplicação. O lado PHP usava Laravel com Eloquent, PHP-FPM e OPcache.

**Mediana de requisições por segundo em três medições de 30 segundos:**

| Conexões simultâneas | Laravel C | Laravel PHP |
|---|---:|---:|
| 16 | 3.960,24 | 326,27 |
| 64 | 5.973,24 | 345,15 |
| 256 | 5.568,12 | 254,09 |

Foram **1.439.176 requisições**. As 18 medições passaram na validação de conteúdo, status HTTP e erros de conexão. Erro não entrou na conta como requisição bem-sucedida, por mais que isso ajudasse o gráfico.

Os números valem para essas aplicações e essa configuração. O C implementa uma fração do que o Laravel oferece. O PostgreSQL compartilhado tinha limite de 1 CPU e chegou a esse limite em uma observação durante o tráfego do C. Também houve variação entre as rodadas. Os [dados brutos e as limitações](benchmarks/2026-12-04/report.md) estão publicados para quem quiser conferir.

O marketing já queria imprimir “o framework mais rápido do mundo” numa camiseta. A engenharia pediu para ler o parágrafo anterior.

### Quer conferir na sua máquina?

```sh
make bench
```

A suíte roda um projeto de cada vez, alternando a ordem entre as repetições. São **16, 64 e 256 conexões**, **10 segundos de aquecimento** e **três medições de 30 segundos** por cenário. Leva cerca de 12 minutos.

Cada execução gera `results/<timestamp UTC>/report.md`, com:

- Média e mediana de requisições por segundo.
- Latência média, mediana, p95 e p99 por rodada, com as regras de agregação explicadas no resumo.
- Rodadas inválidas e contagem de erros.
- Quantidade de linhas dos arquivos que implementam o endpoint.

Na mesma pasta ficam os dados brutos, os hashes dos fontes e a configuração do ambiente. O p95 vem direto do histograma do wrk. A execução inicial arquivada ainda não capturava essa medida; o campo ficou sem valor mesmo. Não completamos benchmark no chute.

Também contamos as linhas de rota, controller e model:

| Código de `/api/users/1` | Linhas físicas | Linhas não vazias |
|---|---:|---:|
| Laravel C | 36 | 32 |
| Laravel PHP | 54 | 45 |

No C, os headers entram na soma. Comentários e declarações também contam. Ficam de fora, nos dois projetos, os testes, a infraestrutura e o código compartilhado de framework, ORM e servidor. São as linhas desses arquivos de aplicação, não um Laravel inteiro implementado em 36 linhas.

[Metodologia, regras de agregação e como reproduzir, em inglês](docs/BENCHMARKS.md).

## E vocês testaram isso?

Pior que sim.

```sh
make smoke    # HTTP, escape JSON, atualizações no banco, indisponibilidade e recuperação
make memory   # Imagem separada com sanitizers; as medições não usam sanitizers
```

Na revisão do primeiro benchmark completo, passaram a suíte de integração e as verificações com AddressSanitizer, UndefinedBehaviorSanitizer e detecção de vazamentos. O teste de integração também derruba o PostgreSQL, confere o `503`, sobe o banco de novo e verifica a recuperação.

A carga inicial tem 10.000 usuários. Buscar só o Taylor já estava parecendo perseguição.

[Comandos de desenvolvimento e compilação nativa, em inglês](docs/DEVELOPMENT.md).

## Perguntas que vão aparecer na reunião

**Isso está pronto para substituir o Laravel?**

Está pronto para buscar um usuário. Vamos respeitar as etapas.

**Dá para adicionar outro endpoint?**

Dá. Mas aí vamos precisar atualizar a apresentação inteira.

**Quem aprovou fazer isso em C?**

Essa informação não consta no core dump.

**Por que tem IA envolvida?**

Para ninguém precisar assumir a autoria sozinho.

## Próximos passos

1. Buscar um usuário. Feito.
2. Medir quanto tempo leva para buscar um usuário. Feito.
3. Escrever um manifesto sobre a experiência de buscar um usuário. Em andamento.
4. Entregar o segundo endpoint depois da próxima rodada de investimento.
5. Lançar o Pointer Cloud: cobrança por byte alocado. Liberar memória só no plano enterprise.
6. Comprar o garbage collector e encerrar as atividades dele para “simplificar o portfólio”.

Os dois primeiros itens existem. O restante precisa de alguém da gestão de produto para nos impedir.

## Quer participar dessa decisão?

Pull requests são bem-vindos. A ideia é manter o código pequeno, os testes reproduzíveis e o README muito mais empolgado do que a quantidade de funcionalidades justifica.

Se adicionar algo ao ORM, traga testes e explique quem libera a memória. “Achei que era você” não vale como estratégia de gerenciamento.

## Licença e agradecimentos

O código usa a licença [MIT](LICENSE). As dependências mantêm suas próprias licenças.

A inspiração veio do [pihedy/laravel-cobol](https://github.com/pihedy/laravel-cobol). Passe lá e deixe uma estrela. Sem aquele projeto, talvez tivéssemos usado esse tempo para algo útil.

Laravel e os nomes do seu ecossistema pertencem aos respectivos titulares. Este é um projeto satírico independente, sem vínculo oficial ou endosso dos responsáveis pelo Laravel.

**Laravel C. Faça algo incrível. Depois veja quem vai dar `free()`.**
