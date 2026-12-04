#pragma once
/**
 * @file
 * @brief Map<K,V> — хеш-таблица (метод цепочек) на Kernel::Array.
 *
 * Ассоциативный контейнер ключ→значение: Insert/Find/Contains/Remove/
 * operator[]/Size/Clear. Хеширование через Util::Hash<K> (FNV-1a для
 * строк), разрешение коллизий — цепочки в бакетах, автоматический
 * rehash при load factor > 2. Без std.
 *
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine {
  namespace Kernel {

    namespace Util {
      /// Хеш Kernel::String (FNV-1a по байтам).
      template <>
      struct Hash<Kernel::String> {
        inline size_t operator()(const Kernel::String& key) const noexcept {
          return static_cast<size_t>(Algo::fnv1a_bytes(key.c_str(), key.size()));
        }
      };
    }

    /// Ассоциативный массив ключ→значение (хеш-таблица, цепочки).
    template <class K, class V, class Hash = Util::Hash<K>>
    class Map {
      struct Entry {
        K key;
        V value;
      };
      Array<Array<Entry>> buckets_;
      size_t size_ = 0;
      Hash hash_;
      /// mask_ = cap-1 для капасити-степени двойки (быстрый & вместо %);
      /// 0 — fallback на % для произвольного Rehash(newcap).
      size_t mask_ = 7;

      RG_FORCEINLINE size_t bucket_idx(size_t h) const {
        return mask_ != 0 ? (h & mask_) : (h % buckets_.size());
      }
      static RG_FORCEINLINE size_t mask_for(size_t cap) {
        return (cap != 0 && (cap & (cap - 1)) == 0) ? cap - 1 : 0;
      }

    public:
      Map() { buckets_.resize(8); mask_ = 7; }

      /// Перестроить бакеты под новую ёмкость (все элементы сохраняются).
      /// Вызывается автоматически при load factor > 2; доступен и явно.
      void Rehash(size_t newcap) {
        if (newcap == 0) return;
        Array<Array<Entry>> newb;
        newb.resize(newcap);
        const size_t nmask = mask_for(newcap);
        for (size_t i = 0; i < buckets_.size(); ++i)
          for (size_t j = 0; j < buckets_[i].size(); ++j) {
            Entry& e = buckets_[i][j];
            const size_t h = hash_(e.key);
            newb[nmask != 0 ? (h & nmask) : (h % newcap)].push_back(Util::move(e));
          }
        buckets_ = static_cast<Array<Array<Entry>>&&>(newb);
        mask_ = nmask;
      }

      /// Число бакетов (ёмкость хеш-таблицы).
      size_t BucketCount() const { return buckets_.size(); }

      /// Число элементов.
      size_t Size() const { return size_; }
      /// Пуста ли таблица.
      bool Empty() const { return size_ == 0; }

      /// Найти значение по ключу; nullptr если нет.
      V* Find(const K& key) {
        if (buckets_.empty()) return nullptr;
        Array<Entry>& b = buckets_[bucket_idx(hash_(key))];
        for (size_t i = 0; i < b.size(); ++i)
          if (b[i].key == key) return &b[i].value;
        return nullptr;
      }
      /// Найти (const).
      const V* Find(const K& key) const {
        if (buckets_.empty()) return nullptr;
        const Array<Entry>& b = buckets_[bucket_idx(hash_(key))];
        for (size_t i = 0; i < b.size(); ++i)
          if (b[i].key == key) return &b[i].value;
        return nullptr;
      }
      /// Есть ли ключ.
      bool Contains(const K& key) const { return Find(key) != nullptr; }

      /// Вставить/обновить пару (копируемое значение).
      void Insert(const K& key, const V& value) {
        if (V* p = Find(key)) { *p = value; return; }
        if (size_ >= buckets_.size() * 2) Rehash(buckets_.size() * 2);
        buckets_[bucket_idx(hash_(key))].push_back(Entry{ key, value });
        ++size_;
      }

      /// Вставить/обновить пару (move-only значение, напр. UniquePtr).
      void Insert(const K& key, V&& value) {
        if (V* p = Find(key)) { *p = Util::move(value); return; }
        if (size_ >= buckets_.size() * 2) Rehash(buckets_.size() * 2);
        buckets_[bucket_idx(hash_(key))].push_back(Entry{ key, Util::move(value) });
        ++size_;
      }

      /// Доступ по ключу (вставляет V{} если нет).
      V& operator[](const K& key) {
        if (V* p = Find(key)) return *p;
        Insert(key, V{});
        return *Find(key);
      }

      /// Удалить ключ; true если был.
      bool Remove(const K& key) {
        if (buckets_.empty()) return false;
        Array<Entry>& b = buckets_[bucket_idx(hash_(key))];
        for (size_t i = 0; i < b.size(); ++i)
          if (b[i].key == key) { b.erase(i); --size_; return true; }
        return false;
      }

      /// Очистить.
      void Clear() {
        for (size_t i = 0; i < buckets_.size(); ++i) buckets_[i].clear();
        size_ = 0;
      }
    };

  }
}