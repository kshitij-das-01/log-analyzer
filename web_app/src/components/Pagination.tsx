// Pagination controls — previous/next buttons and page input.

interface PaginationProps {
  page: number;
  totalPages: number;
  onPageChange: (page: number) => void;
}

export function Pagination({ page, totalPages, onPageChange }: PaginationProps) {
  if (totalPages <= 1) return null;

  const goToPage = (nextPage: number) => {
    const clamped = Math.max(1, Math.min(totalPages, nextPage));
    onPageChange(clamped);
  };

  return (
    <div className="flex items-center justify-between px-4 py-3 border-t border-primary-200 bg-primary-50">
      <div className="text-sm text-primary-600">
        Page <span className="font-medium">{page}</span> of <span className="font-medium">{totalPages}</span>
      </div>
      <div className="flex items-center gap-2">
        <button
          onClick={() => goToPage(page - 1)}
          disabled={page <= 1}
          className="btn-outline px-3"
        >
          Previous
        </button>
        <input
          type="number"
          value={page}
          min={1}
          max={totalPages}
          onChange={(e) => {
            const v = parseInt(e.target.value, 10);
            if (!isNaN(v)) goToPage(v);
          }}
          onBlur={() => goToPage(page)}
          className="w-12 text-center input border-0 bg-transparent focus:ring-0"
        />
        <button
          onClick={() => goToPage(page + 1)}
          disabled={page >= totalPages}
          className="btn-outline px-3"
        >
          Next
        </button>
      </div>
    </div>
  );
}
