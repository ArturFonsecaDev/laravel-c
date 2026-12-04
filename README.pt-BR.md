# Laravel C

[English](README.md) · **Português brasileiro**

### O framework PHP. Sem PHP. Sem supervisão de um adulto.

**Rotas expressivas. Models fluentes. Comportamento indefinido com roadmap de produto.**

Laravel C traz a experiência de desenvolvimento que você ama para uma linguagem em que uma variável pode sobreviver ao próprio direito de existir. Mantivemos os controllers, os models e a marca Artisan. Trocamos o garbage collector pela responsabilidade individual.

O C é de **Como isso foi aprovado?**

> **Paródia independente. Executável de verdade. Um endpoint que realmente funciona.**
> Este projeto não tem vínculo com o Laravel nem é endossado por seus mantenedores. As piadas são ambiciosas. A implementação é propositalmente pequena.

## Como chegamos até aqui

Este projeto foi inspirado no **[pihedy/laravel-cobol](https://github.com/pihedy/laravel-cobol)**, que nos deu a ideia de levar a experiência do Laravel para uma linguagem que tinha outros planos.

Depois de ver Laravel em COBOL, fizemos a única pergunta que uma equipe de engenharia responsável poderia fazer:

**E se o framework também pudesse derrubar o framework?**

Os créditos pela inspiração vão para aquele projeto. Este repositório contém uma implementação independente em C e um incidente completamente separado esperando para acontecer.

## O futuro é alocado manualmente

Você já confia no C para cuidar do sistema operacional, do banco de dados e do compilador. Certamente ele dá conta de buscar um usuário.

Laravel C tem visão full stack e orçamento de um endpoint. Nossa arquitetura percorre a pilha inteira. Às vezes, passa do final dela.

| Necessidade do negócio | Nossa solução |
|---|---|
| Felicidade de quem desenvolve | `Route.get(...)` |
| Acesso elegante aos dados | `User.find(1)` |
| Escalabilidade horizontal | Quatro processos combinando de se ignorar |
| Gerenciamento de memória | Responsabilidade direta. Consequências diretas. |
| Serverless | Uma meta. Um ponteiro ruim o suficiente elimina o servidor. |
| Cloud native | Está tudo no Docker, então os ponteiros têm moradia. |
| Pronto para IA | Um agente escreveu C. Um humano autorizou o daemon do Docker. |
| Abstrações de custo zero | A fatura chega durante o debugging. |
| Suporte enterprise | Abra uma issue. Faremos uma expressão de preocupação. |

## Instale as consequências

Você precisa de Docker Engine, Compose v2 e um shell POSIX. Make é opcional. Os containers trazem os compiladores, o PHP, o PostgreSQL e o gerador de carga. O primeiro build baixa as dependências; os seguintes baixam o que restou do seu otimismo.

```sh
make up
make smoke
make bench
```

- **C:** <http://localhost:8080/api/users/1>
- **PHP, nosso grupo de controle:** <http://localhost:8081/api/users/1>

Os dois retornam o mesmo usuário do PostgreSQL:

```json
{"id":1,"name":"Taylor","email":"taylor@example.com"}
```

Não precisa instalar PHP, Composer ou ferramentas de C na máquina. Containerizamos a discussão inteira.

<details>
<summary>Tenho Docker, mas me recuso a instalar Make por uma questão de princípios.</summary>

```sh
docker compose up --build -d --wait
docker compose cp laravel:/app/composer.lock baseline/laravel/composer.lock
sh scripts/smoke.sh
sh scripts/bench.sh
docker compose down
```

</details>

`make down` para o ambiente e preserva o volume do banco. As portas ficam vinculadas ao localhost. As credenciais e a chave da aplicação no Compose são dados descartáveis do ambiente de benchmark.

## Rotas expressivas, agora com arquivos de cabeçalho

```c
// routes/api.c
return Route.get("/api/users/{id}", UserController.show);
```

Essa declaração de rota funciona de verdade. O ponteiro de função agora tem cargo no LinkedIn.

## Eloquent, depois do corte de orçamento

A definição inteira do model:

```c
// app/Models/User.c
MODEL(User, "users", "id, name, email");
```

O controller pode retorná-lo diretamente:

```c
respond_model(request, User.find(id));
```

Ou você pode abraçar a experiência fluente:

```c
respond_model(request, User.query().where("id", 1).first());
```

C não suporta `User::find(1)`, então usamos `User.find(1)`. Remover um dos dois-pontos reduziu o custo de pontuação em 50%. O departamento de relações com investidores já foi comunicado.

`respond_model` consome o resultado. Quando você usar um resultado diretamente, libere-o:

```c
ModelResult user = User.find(1);

// Admire seus atributos hidratados.
model_release(&user);
```

O ORM suporta `find`, um único predicado inteiro sobre `id` e `first`. Não há escrita, relacionamentos ou filtros arbitrários. Cada thread tem uma única cadeia fluente imediata; termine uma antes de começar outra. `find` é independente dessa cadeia. [Contrato real da API, em inglês](docs/API.md).

## Ter todas as funcionalidades é um estado de espírito

| Funcionalidade | Status na engenharia | Status no marketing |
|---|---|---|
| Rotas GET expressivas | Implementadas com um parâmetro `{id}` no final | Revolução do roteamento |
| Controllers | Implementados | O MVC foi salvo |
| Models de leitura | Implementados | Eloquent, espiritualmente |
| PostgreSQL | Consultas parametrizadas reais via libpq | Sinergia de dados alcançada |
| JSON | Serialização real via json-c | Liderança de pensamento estruturado |
| Artisan | `serve`, `list`, `--version` | Uma plataforma de produtividade |
| Suíte de benchmark | Real, reproduzível e valida cada resposta | Um gráfico com consequências |
| Blade | Não implementado | Estratégia de strings em análise |
| Filas | Não implementadas | Toda requisição já espera alguma coisa |
| Autenticação | Não implementada | Por favor, não coloque isso na internet |
| Garbage collector | Não implementado | Sem palpites não solicitados sobre memória |
| Segundo endpoint | Não implementado | Aguardando a rodada Série A |

O parsing HTTP é feito pelo libevent. As conexões com PostgreSQL são criadas depois do fork e reutilizadas por cada worker. O roteamento, a hidratação dos models e as consultas ao banco são reais. É uma aplicação pequena com conveniências de framework; não substitui o Laravel.

## Fizemos benchmark da piada

Poderíamos ter digitado um número grande em uma tabela. Em vez disso, escrevemos um script para o gerador de carga e demos uma cota de CPU ao banco. O departamento de README achou pouco produtivo.

A [primeira execução completa](benchmarks/2026-12-04/report.md) mediu `GET /api/users/1` com consulta real ao PostgreSQL, Nginx na frente das duas aplicações, quatro workers por aplicação e Laravel PHP usando Eloquent com PHP-FPM e OPcache.

**Mediana de requisições por segundo em três medições de 30 segundos:**

| Conexões simultâneas | Laravel C | Laravel PHP |
|---|---:|---:|
| 16 | 3.960,24 | 326,27 |
| 64 | 5.973,24 | 345,15 |
| 256 | 5.568,12 | 254,09 |

As 18 medições passaram na validação de conteúdo, HTTP e socket: **1.439.176 requisições de verdade**. Nenhum erro foi promovido a ganho de desempenho.

Esses resultados descrevem esta aplicação pequena em C e esta configuração de PHP-FPM. Não demonstram superioridade geral entre frameworks. A instância compartilhada do PostgreSQL tinha cota de 1 CPU e atingiu esse limite em uma observação durante o tráfego do C. Houve variação entre as repetições. [Dados brutos e limitações](benchmarks/2026-12-04/report.md).

O marketing interpretou os resultados como autorização para encomendar moletons. A engenharia pediu outra medição.

### Rode sua própria discussão

```sh
make bench
```

A suíte executa as duas aplicações em sequência com **16 / 64 / 256 conexões**, **10 segundos de aquecimento** e **três medições de 30 segundos** por cenário. Reserve aproximadamente 12 minutos. Ela grava `results/<timestamp UTC>/report.md` com:

- Média e mediana de requisições por segundo.
- Latência média, mediana, p95 e p99 por rodada, além de agregações explicadas no resumo.
- Rodadas inválidas e contagem de erros.
- Contagem de linhas do endpoint, incluindo os arquivos exatos usados na soma.
- Arquivos ao lado com dados brutos, hashes dos fontes e registros da configuração do ambiente.

A execução inicial arquivada é anterior à captura de p95. O p95 que faltava não foi reconstruído na base do sentimento. O script atual lê o p95 diretamente do histograma do wrk.

| Código da aplicação para `/api/users/1` | Linhas físicas | Linhas não vazias |
|---|---:|---:|
| Laravel C | 36 | 32 |
| Laravel PHP | 54 | 45 |

A contagem inclui os arquivos de rota, controller e model, inclusive os headers do C. Comentários e declarações entram na soma. O código compartilhado de framework, ORM e servidor, os testes e a infraestrutura ficam de fora nos dois lados. É uma comparação do código da aplicação, não uma afirmação de que implementamos o Laravel em 36 linhas de C.

[Metodologia do benchmark, regras de agregação e reprodução, em inglês](docs/BENCHMARKS.md).

## Garantia de qualidade, contra todas as expectativas

```sh
make smoke    # HTTP, escape JSON, atualizações no banco, indisponibilidade e recuperação
make memory   # Imagem separada com sanitizers; as medições não usam sanitizers
```

A suíte de integração e as verificações com AddressSanitizer, UndefinedBehaviorSanitizer e detecção de vazamentos passaram na revisão usada no primeiro benchmark completo. Conferimos os ponteiros antes de convidar os investidores.

Status suportados: `200`, `400` para IDs inválidos, `404` para rotas ou usuários inexistentes, `405` para métodos não suportados na rota e `503` para banco indisponível. Os IDs são inteiros positivos de 32 bits. A carga inicial contém 10.000 usuários porque um usuário só não era enterprise o suficiente.

[Comandos de desenvolvimento e compilação nativa, em inglês](docs/DEVELOPMENT.md).

## Depoimentos de pessoas que não existem

> “Nossa stack finalmente está cheia. O debugger confirmou.”
> — Um CTO imaginário

> “Migramos de PHP para C e viramos uma empresa de sistemas imediatamente.”
> — Um fundador fictício atualizando a bio

> “Pedi um framework. Ganhei um aviso do compilador e participação societária.”
> — Uma pessoa desenvolvedora sênior hipotética

## Roadmap

1. Buscar um usuário.
2. Medir o desempenho de buscar um usuário.
3. Publicar um manifesto arquitetural sobre buscar um usuário.
4. Adicionar um segundo endpoint depois que acabar o congelamento de contratações.
5. Lançar Pointer Cloud. Cobrança por byte alocado. Liberar memória é recurso enterprise.
6. Comprar o garbage collector e descontinuá-lo.

Só os dois primeiros são entregas de engenharia. O resto é um pedido de socorro à gestão de produto.

## Contribuindo

Pull requests são bem-vindos. Mantenha a implementação pequena, as medições reproduzíveis e a confiança do README desproporcional. Novos recursos do ORM devem vir com testes e uma explicação de quem é dono da memória.

Por favor, leia o diff. O CTO fictício da seção anterior não está de plantão.

## Licença e créditos

Código: [MIT](LICENSE). As dependências mantêm suas próprias licenças.

A ideia foi inspirada no [pihedy/laravel-cobol](https://github.com/pihedy/laravel-cobol). Dê uma estrela para aquele projeto se ele também fez você formular uma pergunta que deveria ter continuado retórica.

Laravel e os nomes do seu ecossistema pertencem aos respectivos titulares. Este é um projeto satírico independente, não um port oficial ou um produto endossado.

**Laravel C. Faça algo maravilhoso. Depois lembre onde você alocou.**
